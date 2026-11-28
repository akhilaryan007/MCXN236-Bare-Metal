
#include "FLEXCAN.h"

volatile uint8_t can_test_status = 0U;

int main(void)
{
    CAN_Msg_t rx_msg;

    const uint8_t tx_data[8] =
    {
        0x01U, 0x02U, 0x03U, 0x04U,
        0x05U, 0x06U, 0x07U, 0x08U
    };

    if (!FlexCAN1_Init())
    {
        can_test_status = 1U;
        while (1) {}
    }

    /* Transmit ID 0x123 through MB0 */
    if (!FlexCAN1_Transmit(0U, 0x123U, tx_data, 8U))
    {
        can_test_status = 2U;
        while (1) {}
    }

    /* Wait for MB4 receive flag */
    if (!CAN_WaitForSet(&FLEXCAN1->IFLAG1, (1UL << 4)))
    {
        can_test_status = 3U;
        while (1) {}
    }

    /* Receive the looped-back frame */
    if (FlexCAN1_Receive(4U, &rx_msg))
    {
        if ((rx_msg.id == 0x123U) &&
            (rx_msg.dlc == 8U) &&
            (rx_msg.data[0] == 0x01U) &&
            (rx_msg.data[7] == 0x08U))
        {
            can_test_status = 4U; /* PASS */
        }
        else
        {
            can_test_status = 5U; /* Data mismatch */
        }
    }
    else
    {
        can_test_status = 6U; /* Receive failed */
    }

    while (1) {}
}
