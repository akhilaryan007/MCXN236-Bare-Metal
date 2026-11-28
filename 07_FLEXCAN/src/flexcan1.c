#include "FLEXCAN.h"


/*===========================================================================
 * PUBLIC INITIALIZATION FUNCTION
 *===========================================================================*/


bool FlexCAN1_Init(void)
{

    CAN1_BoardInit();

    if (!CAN_EnterFreezeMode())
    {
        return false;
    }
    FLEXCAN_INIT();
    CAN_PIN_MUX();
    FREEZE_MODE_ENABLE();
    FlexCAN_ConfigureBitTiming();
    CAN_ClearMessageBuffers();
    CAN_ConfigRxMBs();
    CAN_ConfigTxMBs();
    CAN_ExitFreezeMode();
        /* Polling mode: interrupts are not enabled */
    FLEXCAN1->IMASK1 = 0U;
    FLEXCAN1->IMASK2 = 0U;
    return true;
}

/*===========================================================================
 * TRANSMIT
 *===========================================================================*/


 bool FlexCAN1_Transmit(uint8_t mb,
                       uint32_t id,
                       const uint8_t *data,
                       uint8_t dlc)
{
    if ((data == 0) ||
        (id > 0x7FFU) ||
        (dlc > 8U))
    {
        return false;
    }

    if ((mb != CAN1_TX_MB0) && (mb != CAN1_TX_MB1))
    {
        return false;
    }

    /* Check that the TX MB is inactive */
    uint32_t cs = FLEXCAN1->RAMn[MB_CS(mb)];

    if (((cs >> 24) & 0x0FU) != MB_CODE_TX_INACTIVE)
    {
        return false;
    }

    /*
     * Pack payload in big-endian byte order.
     * Caller must provide an eight-byte data buffer.
     */
    uint32_t data0 =
          ((uint32_t)data[0] << 24)
        | ((uint32_t)data[1] << 16)
        | ((uint32_t)data[2] << 8)
        |  (uint32_t)data[3];

    uint32_t data1 =
          ((uint32_t)data[4] << 24)
        | ((uint32_t)data[5] << 16)
        | ((uint32_t)data[6] << 8)
        |  (uint32_t)data[7];

    /* Clear previous completion flag */
    FLEXCAN1->IFLAG1 = (1UL << mb);

    /* Write payload */
    FLEXCAN1->RAMn[MB_DATA0(mb)] = data0;
    FLEXCAN1->RAMn[MB_DATA1(mb)] = data1;

    /* Write standard identifier */
    FLEXCAN1->RAMn[MB_ID(mb)] = CAN_STD_ID(id);

    /*
     * Write CODE last to activate transmission.
     * IDE and RTR remain zero for a standard data frame.
     */
    FLEXCAN1->RAMn[MB_CS(mb)] =
          MB_CS_CODE(MB_CODE_TX_DATA)
        | MB_CS_DLC(dlc);

    /* Wait for transmission completion */
    if (!CAN_WaitForSet(&FLEXCAN1->IFLAG1, (1UL << mb)))
    {
        return false;
    }

    /* Clear TX completion flag */
    FLEXCAN1->IFLAG1 = (1UL << mb);

    return true;
}

/*===========================================================================
 * RECEIVE
 *===========================================================================*/

bool FlexCAN1_Receive(uint8_t mb, CAN_Msg_t *msg)
{
    if (msg == 0)
    {
        return false;
    }

    if ((mb != CAN1_RX_MB0) &&
        (mb != CAN1_RX_MB1) &&
        (mb != CAN1_RX_MB2))
    {
        return false;
    }

    /* Read CS first to lock the received MB */
    uint32_t cs = FLEXCAN1->RAMn[MB_CS(mb)];

    uint8_t code = (uint8_t)((cs >> 24) & 0x0FU);

    if ((code != MB_CODE_RX_FULL) &&
        (code != MB_CODE_RX_OVERRUN))
    {
        return false;
    }

    /* Read identifier */
    msg->id =
        (FLEXCAN1->RAMn[MB_ID(mb)] >> 18) & 0x7FFU;

    /* Read payload */
    uint32_t data0 = FLEXCAN1->RAMn[MB_DATA0(mb)];
    uint32_t data1 = FLEXCAN1->RAMn[MB_DATA1(mb)];

    msg->data[0] = (uint8_t)(data0 >> 24);
    msg->data[1] = (uint8_t)(data0 >> 16);
    msg->data[2] = (uint8_t)(data0 >> 8);
    msg->data[3] = (uint8_t)data0;

    msg->data[4] = (uint8_t)(data1 >> 24);
    msg->data[5] = (uint8_t)(data1 >> 16);
    msg->data[6] = (uint8_t)(data1 >> 8);
    msg->data[7] = (uint8_t)data1;

    msg->dlc = (uint8_t)((cs >> 16) & 0x0FU);

    msg->timestamp = (uint16_t)(cs & 0xFFFFU);

    /*
     * Reading TIMER unlocks the receive MB after reading its
     * CS and data registers.
     */
    (void)FLEXCAN1->TIMER;

    /* Clear receive flag */
    FLEXCAN1->IFLAG1 = (1UL << mb);

    return true;
}

