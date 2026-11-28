#ifndef FLEXCAN_H
#define FLEXCAN_H

#include "MCXN236.h"
#include <stdint.h>

static inline void FLEXCAN_INIT(void)
{
    AHBCLKCTRLSET2 = (1 << 15);    // ENABLE CLOCK

    FLEXCAN1CLKSEL &= ~(0x7U << 0);   // clear the selection bits

    FLEXCAN1CLKSEL |= (0x3U << 0);      // select FRO_HF clock and clock div div+1

    /* Reset and halt the divider */
    FLEXCAN1CLKDIV  = CLKDIV_HALT | CLKDIV_RESET;   // reset the divider

    /* Configure divide-by-one and keep divider halted */
    FLEXCAN1CLKDIV = CLKDIV_HALT;

    /* Release divider */
    FLEXCAN1CLKDIV &= ~CLKDIV_HALT;

    /* Wait until divider reports stable */
    while ((FLEXCAN1CLKDIV & CLKDIV_UNSTAB) != 0U)
    {

    }

    PRESETCTRLCLR2  = (1<<15);            // Release FlexCAN1 from peripheral reset


}

static inline void CAN_PIN_MUX(void)
{
    AHBCLKCTRLSET0 = (1<<17);  // PORT4 CLOCK SELECTION

    PCR15 &=  ~(0xFU << 8U);    // CAN RX
    PCR15 |= (0xB << 8U);
    PCR15 |= (1<<12);            //IBE input buffer enable

    PCR16 &= ~(0xFU << 8U);     // CAN TX
    PCR16 |= (0xB << 8U);

}

static inline void FREEZE_MODE_ENABLE(void)
{
    CAN1 &=~(1<<31);        /*Clear the MODULE DISABLE*/

    CAN1 &=~(1<<28);        /*HALT CLEAR*/
    CAN1 |=(1<<28);         /*HALT SET*/

    CAN1 &= ~(1<<30);       /*FREEZE CLEAR*/
    CAN1 |= (1<<30);        /*FREEZE SET*/

    while(!(CAN1 & (1U<<24)))
    {
            // Wait for FRZACK 
    }
    // CAN1 = CAN1>>24&1; 
    // CAN1 = CAN1>>27&1;   INDICATES THE NOTRDY      
}

static inline void CAN_ExitFreezeMode(void)
{
    CAN1 &=~(1<<28);        /*HALT CLEAR*/
    /* Wait until Freeze mode is released */
    while (CAN1 & (1U << 24))
    {
        // Wait for FRZACK to clear
    }
      // CAN1 = CAN1>>27&1;   INDICATES THE NOTRDY  
}

/* CTRL1 Bit Timing Configuration */

/* PRESDIV = 5 (Division factor = 6) */
#define CAN_PRESDIV     (5U << 24)

/* RJW = 2 (3 TQ) */
#define CAN_RJW         (2U << 22)

/* PSEG1 = 6 (7 TQ) */
#define CAN_PSEG1       (6U << 19)

/* PSEG2 = 2 (3 TQ) */
#define CAN_PSEG2       (2U << 16)

/* Enable Internal Loopback */
#define CAN_LPB         (1U << 12)

/* PROPSEG = 4 (5 TQ) */
#define CAN_PROPSEG     (4U << 0)

/* CTRL1 Configuration Mask */
#define CAN_CTRL1_MASK  (0xFFFF1007U)

/* Combined CTRL1 Configuration */
#define CAN_CTRL1_CONFIG (CAN_PRESDIV | \
                          CAN_RJW     | \
                          CAN_PSEG1   | \
                          CAN_PSEG2   | \
                          CAN_LPB     | \
                          CAN_PROPSEG)


static inline void FlexCAN_ConfigureBitTiming(void)
{
    /* Read current CTRL1 register */
    uint32_t reg = FLEXCAN1->CTRL1;

    /* Clear bit timing and loopback fields */
    reg &= ~CAN_CTRL1_MASK;

    /* Apply new bit timing and loopback configuration */
    reg |= CAN_CTRL1_CONFIG;

    /* Write configuration */
    FLEXCAN1->CTRL1 = reg;
}

static inline void CAN_ClearMessageBuffers(void)
{
    for (uint32_t i = 0U; i < ((CAN1_MAX_MB + 1U) * 4U); i++)
    {
        FLEXCAN1->RAMn[i] = 0U;
    }

    /* Clear flags for MB0 through MB6 (write-one-to-clear) */
    FLEXCAN1->IFLAG1 = 0x0000007FU;
}


/*===========================================================================
    CONFIGURE RECIEVE MESSAGE BUFFERS
 *===========================================================================*/

static void CAN_ConfigRxMBs(void)
{
    /* MB4: Standard ID 0x123 — exact match */
    FLEXCAN1->RXIMR[CAN1_RX_MB0] = CAN_MASK_EXACT_11BIT;

    FLEXCAN1->RAMn[MB_ID(CAN1_RX_MB0)] =
        CAN_STD_ID(0x123U);

    FLEXCAN1->RAMn[MB_CS(CAN1_RX_MB0)] =
        MB_CS_CODE(MB_CODE_RX_EMPTY);


    /* MB5: Standard ID 0x456 — exact match */
    FLEXCAN1->RXIMR[CAN1_RX_MB1] = CAN_MASK_EXACT_11BIT;

    FLEXCAN1->RAMn[MB_ID(CAN1_RX_MB1)] =
        CAN_STD_ID(0x456U);

    FLEXCAN1->RAMn[MB_CS(CAN1_RX_MB1)] =
        MB_CS_CODE(MB_CODE_RX_EMPTY);


    /* MB6: Standard IDs 0x120–0x12F */
    FLEXCAN1->RXIMR[CAN1_RX_MB2] = CAN_MASK_RANGE_120_12F;

    FLEXCAN1->RAMn[MB_ID(CAN1_RX_MB2)] =
        CAN_STD_ID(0x120U);

    FLEXCAN1->RAMn[MB_CS(CAN1_RX_MB2)] =
        MB_CS_CODE(MB_CODE_RX_EMPTY);
}

/*===========================================================================
    CONFIGURE TRANSMIT MESSAGE BUFFERS
 *===========================================================================*/

static void CAN_ConfigTxMBs(void)
{
    FLEXCAN1->RAMn[MB_CS(CAN1_TX_MB0)] =
        MB_CS_CODE(MB_CODE_TX_INACTIVE);

    FLEXCAN1->RAMn[MB_CS(CAN1_TX_MB1)] =
        MB_CS_CODE(MB_CODE_TX_INACTIVE);
}


#endif






