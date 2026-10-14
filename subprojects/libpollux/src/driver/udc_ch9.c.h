/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#pragma once

/******************************************************************************/
/* Setup packet handling */

/* Note: Functions here return true if setup packet has been handled and no
 *       further processing is needed. */

static bool ch9_std_get_status(const struct usb_setup_packet *setup)
{
    uint16_t status;
    uint8_t ep;

    if (!usb_reqtype_is_to_host(setup)) {
        return false;
    }

    if (setup->wValue != 0 || setup->wLength != 2) {
        return false;
    }

    switch (setup->RequestType.recipient) {
    case USB_REQTYPE_RECIPIENT_DEVICE:
        if (setup->wIndex != 0) {
            break;
        }
        status = udc.status;
        goto done;

    case USB_REQTYPE_RECIPIENT_INTERFACE:
        if (udc.configuration == 0 || setup->wIndex != 0) {
            break;
        }
        status = 0;
        goto done;

    case USB_REQTYPE_RECIPIENT_ENDPOINT:
        ep = setup->wIndex & 0x8F;
        if (udc.configuration == 0 || USB_EP_GET_IDX(ep) == 0 || ep >= 16) {
            break;
        }
        status = udc_ep_is_halted(ep);
        goto done;

    default:
        break;
    }

    return false;

done:
    udc_ep0_xfer(&status, sizeof(status), NULL);
    return true;
}

static bool ch9_std_clear_feature(const struct usb_setup_packet *setup)
{
    if (!usb_reqtype_is_to_device(setup)) {
        return false;
    }

    switch (setup->RequestType.recipient) {
    case USB_REQTYPE_RECIPIENT_DEVICE:
        if (setup->wValue == USB_SFS_REMOTE_WAKEUP) {
            udc.status &= ~USB_GET_STATUS_REMOTE_WAKEUP;
            goto done;
        }
        break;

    case USB_REQTYPE_RECIPIENT_ENDPOINT:
        if (setup->wValue == USB_SFS_ENDPOINT_HALT) {
            uint8_t ep = setup->wIndex & 0x8F;
            if (USB_EP_GET_IDX(ep) > 0) {
                udc_ep_halt(ep, false);
                goto done;
            }
        }
        break;

    default:
        break;
    }

    return false;

done:
    return true;
}

static bool ch9_std_set_feature(const struct usb_setup_packet *setup)
{
    if (!usb_reqtype_is_to_device(setup)) {
        return false;
    }

    switch (setup->RequestType.recipient) {
    case USB_REQTYPE_RECIPIENT_DEVICE:
        switch (setup->wValue) {
        case USB_SFS_REMOTE_WAKEUP:
            udc.status |= USB_GET_STATUS_REMOTE_WAKEUP;
            goto done;

        case USB_SFS_TEST_MODE:
            if ((setup->wIndex & 0xff) == 0) {
                io_setbits16(UDC_BASE + UDC_TR, UDC_TR_TMD);
                switch ((setup->wIndex >> 8) & 0xff) {
                case USB_SFS_TEST_MODE_J:
                    io_setbits16(UDC_BASE + UDC_TR, UDC_TR_TJS);
                    goto done;

                case USB_SFS_TEST_MODE_K:
                    io_setbits16(UDC_BASE + UDC_TR, UDC_TR_TKS);
                    goto done;

                case USB_SFS_TEST_MODE_SE0_NAK:
                    io_setbits16(UDC_BASE + UDC_TR, UDC_TR_TSNS);
                    goto done;

                case USB_SFS_TEST_MODE_PACKET:
                    io_setbits16(UDC_BASE + UDC_TR, UDC_TR_TPS);
                    goto done;

                default:
                    break;
                }
            }
            break;
        default:
            break;
        }
        break;

    case USB_REQTYPE_RECIPIENT_ENDPOINT:
        if (setup->wValue == USB_SFS_ENDPOINT_HALT) {
            uint8_t ep = setup->wIndex & 0x8F;
            if (USB_EP_GET_IDX(ep) > 0) {
                udc_ep_halt(ep, true);
                goto done;
            }
        }
        break;

    default:
        break;
    }

    return false;

done:
    return true;
}

static bool ch9_std_set_address(const struct usb_setup_packet *setup)
{
    if (!usb_reqtype_is_to_device(setup)) {
        return false;
    }

    if (setup->RequestType.recipient != USB_REQTYPE_RECIPIENT_DEVICE) {
        return false;
    }

    udc.address = setup->wValue & 0x7f;
    io_write16(UDC_BASE + UDC_FAR, udc.address);
    return true;
}

static bool ch9_std_get_descriptor(const struct usb_setup_packet *setup)
{
    if (!usb_reqtype_is_to_host(setup)) {
        return false;
    }

    struct usb_desc_header *desc = NULL;
    int index, len = 0;

    switch ((uint8_t)(setup->wValue>>8)) {
    case USB_DESC_DEVICE:
        desc = get_gadget_desc(dev);
        break;

    case USB_DESC_CONFIGURATION:
        desc = get_gadget_desc(cfg);
        len = ((struct usb_cfg_descriptor *) desc)->wTotalLength;
        break;

    case USB_DESC_STRING:
        index = setup->wValue & 0xff;
        if (index > gadget->desc.nstr) {
            break;
        }
        desc = get_gadget_desc(str[index]);
        break;

    case USB_DESC_DEVICE_QUALIFIER:
        desc = get_gadget_desc(dq);
        break;

    case USB_DESC_OTHER_SPEED:
        desc = get_gadget_desc(other);
        break;

    default:
        break;
    }

    if (desc == NULL) {
        return false;
    }

    if (len == 0) {
        len = desc->bLength;
    }
    len = MIN(len, setup->wLength);
    udc_ep0_xfer(desc, len, NULL);
    return true;
}

static bool ch9_std_get_configuration(const struct usb_setup_packet *setup)
{
    if (!usb_reqtype_is_to_host(setup)) {
        return false;
    }

    if (setup->RequestType.recipient != USB_REQTYPE_RECIPIENT_DEVICE) {
        return false;
    }

    udc_ep0_xfer(&udc.configuration, 1, NULL);
    return true;
}

static bool ch9_std_set_configuration(const struct usb_setup_packet *setup)
{
    if (!usb_reqtype_is_to_device(setup)) {
        return false;
    }

    if (setup->RequestType.recipient != USB_REQTYPE_RECIPIENT_DEVICE) {
        return false;
    }

    if (udc.address == 0) {
        return false;
    }

    uint8_t configuration = setup->wValue & 0xff;

    int res = call_gadget_event(set_config, configuration);
    if (res >= 0) {
        udc.configuration = res;
        return true;
    }

    if (res == -ENOSYS && configuration <= 1) {
        udc.configuration = configuration;
        return true;
    }

    return false;
}

static bool ch9_std_get_interface(const struct usb_setup_packet *setup)
{
    static uint8_t alt_setting = 0;

    if (!usb_reqtype_is_to_host(setup)) {
        return false;
    }

    if (setup->RequestType.recipient != USB_REQTYPE_RECIPIENT_INTERFACE) {
        return false;
    }

    if ((setup->wIndex & 0xff) != 0) {
        return false;
    }

    udc_ep0_xfer(&alt_setting, 1, NULL);
    return true;
}

static bool ch9_std_set_interface(const struct usb_setup_packet *setup)
{
    if (!usb_reqtype_is_to_device(setup)) {
        return false;
    }

    if (setup->RequestType.recipient != USB_REQTYPE_RECIPIENT_DEVICE) {
        return false;
    }

    if (udc.configuration == 0 || setup->wIndex != 0 || setup->wValue != 0) {
        return false;
    }

    return true;
}

static bool ch9_std_handler(const struct usb_setup_packet *setup)
{
    switch (setup->bRequest) {
    case USB_SREQ_GET_STATUS:
        return ch9_std_get_status(setup);

    case USB_SREQ_CLEAR_FEATURE:
        return ch9_std_clear_feature(setup);

    case USB_SREQ_SET_FEATURE:
        return ch9_std_set_feature(setup);

    case USB_SREQ_SET_ADDRESS:
        return ch9_std_set_address(setup);

    case USB_SREQ_GET_DESCRIPTOR:
        return ch9_std_get_descriptor(setup);

    case USB_SREQ_GET_CONFIGURATION:
        return ch9_std_get_configuration(setup);

    case USB_SREQ_SET_CONFIGURATION:
        return ch9_std_set_configuration(setup);

    case USB_SREQ_GET_INTERFACE:
        return ch9_std_get_interface(setup);

    case USB_SREQ_SET_INTERFACE:
        return ch9_std_set_interface(setup);

    default:
        break;
    }

    return false;
}
