// Flash size / RAM size (Memory Map chapter)

#ifndef MCXN236_H
#define MCXN236_H

#include <stdint.h>
#include <stddef.h>
#include<stdbool.h>


void Reset_Handler(void);
// void NMI_Handler (void);

extern int main(void);
 
/* void NMI_Handler (void)
 {
     while (1){ }
 }*/

void Default_Handler(void);

void NMI_Handler(void);
void HardFault_Handler(void);
void MemManage_Handler(void);
void BusFault_Handler(void);
void UsageFault_Handler(void);
void SVC_Handler(void);
void DebugMon_Handler(void);
void PendSV_Handler(void);
void SysTick_Handler(void);

/*INTERRUPT REQ NUMBER */

#define CTIMER0_IRQn    31U

/*Enable Clock*/

#define Reg(addr)  (*(volatile uint32_t *)(addr))    /* #define SQUARE(x)  ((x) * (x))   int result = SQUARE(5)  result=((5)  (5))*/

/*ARM REGISTERS*/

#define  NVIC      Reg(0xE000E100UL)    // NVIC BASE ADDRESS

#define ISER     Reg(0xE000E100UL)   // Interrupt Set Enable Register

#define IPR        Reg( 0xE000E41CUL)  //  Interrupt Priority Register 400 base but 7x4=28-> 400 + 28 = 1CIPR[7]

/*--------------------------------------SYSTEM CLOCK GENERATOR-----------------------------------------------------*/

#define SCG_BASE_ADDRESS    0x40044000UL

#define SCG_CSR             Reg(SCG_BASE_ADDRESS+0x10UL)

#define SCG_OFFSET_RCCR     Reg(SCG_BASE_ADDRESS+0x14UL)   /*  Run Clock Control Register (RCCR)*/

#define SCG_FIRCCSR         Reg(SCG_BASE_ADDRESS+0x300UL)

#define FIRCCFG             Reg(SCG_BASE_ADDRESS+0x3058UL)  

/*---------------------------------------------SYSCON-----------------------------------------------------*/

#define SYSCON                0x40000000UL

#define AHBCLKCTRL0           Reg(SYSCON + 0x200UL)

#define AHBCLKCTRL2            Reg(SYSCON + 0x208UL)

#define AHBCLKCTRLSET0        Reg(SYSCON+0X220UL)

#define AHBCLKCTRLCLR0        Reg(SYSCON+0x240UL)

#define AHBCLKCTRLSET2          Reg(SYSCON + 0x228UL)


static inline void Clock_Enable (void)
{
    AHBCLKCTRLSET0=(1<<23);          /* AHBCLKCTRL Register is a write only register no need to use '|' GPIO 4 */
    AHBCLKCTRLSET0=(1<<17);          /* AHBCLKCTRL Register is a write only register no need to use '|' PORT 4 */
}


static inline void Clock_Disable(void)
{
        AHBCLKCTRLCLR0 = (1U << 23);
        AHBCLKCTRLCLR0 = (1U << 17);
}
// GPIO4 [23]   PORT4 [17]

/*------------------------------------------------------------Peripheral Reset---------------------------------*/

#define PRESETCTRL0         Reg(SYSCON+0x100UL)

#define PRESETCTRLSET0      Reg(SYSCON+0x120UL)

#define PRESETCTRLCLR0      Reg(SYSCON+0X140UL)

#define PRESETCTRL2         Reg(SYSCON + 0x108UL)

#define PRESETCTRLCLR2      Reg(SYSCON + 0x148UL)

static inline void Peripheral_Reset(void)
{
    PRESETCTRLSET0=(1<<23);  /* it is a write only register don't use '|' */
    PRESETCTRLSET0=(1<<17);  

    PRESETCTRLCLR0 = (1<<23);  /*Release GPIO4 */
    PRESETCTRLCLR0 = (1<<17);  /*Release PORT4 */

}

// void Peripheral_Reset(void);

/*-----------------------------------------------------PORT PIN MUX--------------------------------------*/

#define PORT4_Base      0x4011A000UL 

#define PCR19             Reg(PORT4_Base+0xCCUL)


static inline void PIN_MUX(void)
{
    PCR19 &= ~(0xFU << 8);       /*[11:8] needs to clear the MUX bits 15U << 8  PCR19&=~(((1<<4)-1)<<8);*/ 
}

/*-------------------------------------------------GPIO-------------------------------------------------------*/

#define GPIO4      0x4009E000UL

// #define PDIR        Reg(GPIO0+50UL)

// #define PDDR        Reg(GPIO0+54UL)

typedef struct{

    uint32_t Reserved[16];    /* PDOR=40 decimal of 40 calculation Refer definition.md file */

    volatile uint32_t PDOR;     //0x40
    
    volatile uint32_t PSOR;     //0x44

    volatile uint32_t PCOR;     //0X48

    volatile uint32_t PTOR;     //0X4C

    volatile uint32_t PDIR;     //0X50

    volatile uint32_t  PDDR;    //0X54

}GPIO_Type;

#define GPIO4_PTR       ((GPIO_Type *)GPIO4)

/*-------------------------------------------------CTIMER0--------------------------------------------------------------------------*/
 
/*CLOCK ENABLE*/

#define CTIMERCLKSEL0          Reg(SYSCON+0x270UL)

#define AHBCLKCTRLSET1         Reg(SYSCON+0x224UL)   

#define CTIMER0                 0x4000D000UL

typedef struct {
    volatile uint32_t INTERRUPT;  // 0

    volatile uint32_t TCR;      //4

    volatile uint32_t TIMERCOUNTER;        // 8

    volatile uint32_t PRESCALEREG;          //C

    volatile uint32_t PRESCALECOUNTER;      //10

    volatile uint32_t MCR;                  // 14 

    volatile uint32_t MR0;

    volatile uint32_t MR1;

    volatile uint32_t MR2;

    volatile uint32_t MR3;

    volatile uint32_t CCR;

    volatile uint32_t CR0;

    volatile uint32_t CR1;

    volatile uint32_t CR2;

    volatile uint32_t CR3;

    volatile uint32_t EXTERNALMATCH;

}CTIMER_TYPE;

#define CTIMER0_PTR ((CTIMER_TYPE *)CTIMER0)



_Static_assert(offsetof(CTIMER_TYPE, INTERRUPT)       == 0x00, "INTERRUPT offset wrong");
_Static_assert(offsetof(CTIMER_TYPE, TCR)             == 0x04, "TCR offset wrong");

/*-------------------------------LP_UART4--------------------------------------------*/

#define AHBCLKCTRL1     Reg(SYSCON+0x204UL) 

#define PORT1_Base      0x40117000UL

#define LP_FLEXCOMM4_base     0x400B4000UL

#define FLEXCOMM4_PRESETCTRL1     Reg(SYSCON+0x104UL)

#define PRESETCTRLCLR1          Reg(SYSCON+0x144UL)

#define FROHFDIV            Reg(SYSCON + 0x388UL)

#define FCCLKSEL4       Reg(SYSCON+0x2C0UL)

#define PCR_8           Reg(PORT1_Base+0xA0UL)   /*FC4_RX*/

#define PCR_9           Reg(PORT1_Base+0xA4UL)   /*FC4_TX*/

#define PSELID          Reg(LP_FLEXCOMM4_base + 0xFF8UL) /* off set of LP_FC4*/

#define CTRL            Reg(LP_FLEXCOMM4_base + 0x18UL )    /*offset of CTRL*/

#define BAUD            Reg(LP_FLEXCOMM4_base + 0x10UL )    /*offset of BAUD*/

#define DATA            Reg(LP_FLEXCOMM4_base + 0x1CUL)     /* offset of data register */

#define STAT            Reg(LP_FLEXCOMM4_base + 0x14UL)     /* Provie the module status */

#define FIFO            Reg(LP_FLEXCOMM4_base + 0x28UL)     /*FIFO FLUSH TXEMPT TX COUNT*/

#define FLEXCOMM4_CLKDIV_REG   (*(volatile uint32_t *)0x40000860U)

#define CLKDIV_UNSTAB          (1U << 31)
#define CLKDIV_HALT            (1U << 30)
#define CLKDIV_RESET           (1U << 29)

/*-------------------------------------FLEXCAN1_PORT4-----------------------------------------------------------*/
#define FLEXCAN1CLKSEL      Reg(SYSCON + 0x5A8UL)      // clock selection  011b - FRO_HF clock

#define FLEXCAN1CLKDIV      Reg(SYSCON + 0x5ACUL)      // clock Divider

#define PCR15             Reg(PORT4_Base + 0xBCUL)  // 15 RX

#define PCR16               Reg(PORT4_Base + 0xC0UL)  // 16 TX

#define CAN1                Reg(0x400D8000UL)           // CAN1 BASE ADDRESS

typedef struct
{
    volatile uint32_t MCR;              /* 0x000 */
    volatile uint32_t CTRL1;            /* 0x004 */
    volatile uint32_t TIMER;            /* 0x008 */
    volatile uint32_t RESERVED0;        /* 0x00C */
    volatile uint32_t RXMGMASK;         /* 0x010 */
    volatile uint32_t RX14MASK;         /* 0x014 */
    volatile uint32_t RX15MASK;         /* 0x018 */
    volatile uint32_t ECR;              /* 0x01C */
    volatile uint32_t ESR1;             /* 0x020 */
    volatile uint32_t IMASK2;           /* 0x024 */
    volatile uint32_t IMASK1;           /* 0x028 */
    volatile uint32_t IFLAG2;           /* 0x02C */
    volatile uint32_t IFLAG1;           /* 0x030 */
    volatile uint32_t CTRL2;            /* 0x034 */
    volatile uint32_t ESR2;             /* 0x038 */
    volatile uint32_t RESERVED1[2];     /* 0x03C-0x040 */
    volatile uint32_t CRCR;             /* 0x044 */
    volatile uint32_t RXFGMASK;         /* 0x048 */
    volatile uint32_t RXFIR;            /* 0x04C */
    volatile uint32_t CBT;              /* 0x050 */
    volatile uint32_t RESERVED2[11];    /* 0x054-0x07C */
    volatile uint32_t RAMn[128];        /* 0x080-0x27C */
    volatile uint32_t RESERVED3[384];   /* 0x280-0x87C */
    volatile uint32_t RXIMR[32];        /* 0x880-0x8FC */
} FLEXCAN_TYPE;


#define FLEXCAN1  ((FLEXCAN_TYPE *)CAN1)

/* MCR */
#define MCR_MDIS                (1UL << 31)
#define MCR_FRZ                 (1UL << 30)
#define MCR_HALT                (1UL << 28)
#define MCR_NOTRDY              (1UL << 27)
#define MCR_SOFTRST             (1UL << 25)
#define MCR_FRZACK              (1UL << 24)
#define MCR_SRXDIS              (1UL << 17)
#define MCR_IRMQ                (1UL << 16)
#define MCR_FDEN                (1UL << 11)

#define MCR_MAXMB_MASK          0x7FUL
#define MCR_MAXMB(n)            ((uint32_t)(n) & MCR_MAXMB_MASK)


/* CTRL1 */
#define CTRL1_PRESDIV(n)        (((uint32_t)(n) & 0xFFU) << 24)
#define CTRL1_RJW(n)            (((uint32_t)(n) & 0x03U) << 22)
#define CTRL1_PSEG1(n)          (((uint32_t)(n) & 0x07U) << 19)
#define CTRL1_PSEG2(n)          (((uint32_t)(n) & 0x07U) << 16)
#define CTRL1_LPB               (1UL << 12)
#define CTRL1_PROPSEG(n)        ((uint32_t)(n) & 0x07U)


/* Message buffer word indexes */
#define MB_CS(mb)               ((mb) * 4U)
#define MB_ID(mb)               ((mb) * 4U + 1U)
#define MB_DATA0(mb)            ((mb) * 4U + 2U)
#define MB_DATA1(mb)            ((mb) * 4U + 3U)

/* Message buffer CODE values */
#define MB_CODE_RX_BUSY         0x1U
#define MB_CODE_RX_FULL         0x2U
#define MB_CODE_RX_EMPTY        0x4U
#define MB_CODE_RX_OVERRUN      0x6U
#define MB_CODE_TX_INACTIVE     0x8U
#define MB_CODE_TX_DATA         0xCU

/* Message buffer fields */
#define MB_CS_CODE(n)           (((uint32_t)(n) & 0x0FU) << 24)
#define MB_CS_DLC(n)            (((uint32_t)(n) & 0x0FU) << 16)

/* Standard 11-bit ID */
#define CAN_STD_ID(n)           (((uint32_t)(n) & 0x7FFU) << 18)

/* Receive masks */
#define CAN_MASK_EXACT_11BIT    0x1FFC0000UL
#define CAN_MASK_RANGE_120_12F  0x1FC00000UL

/* Configuration */
#define CAN1_MAX_MB             6U
#define CAN1_TX_MB0             0U
#define CAN1_TX_MB1             1U
#define CAN1_RX_MB0             4U
#define CAN1_RX_MB1             5U
#define CAN1_RX_MB2             6U

#define CAN1_TIMEOUT            1000000UL

typedef struct
{
    uint32_t id;
    uint8_t  data[8];
    uint8_t  dlc;
    uint16_t timestamp;
} CAN_Msg_t;


void CAN1_BoardInit(void);

bool FlexCAN1_Init(void);

bool FlexCAN1_Transmit(uint8_t mb,
                       uint32_t id,
                       const uint8_t *data,
                       uint8_t dlc);

bool FlexCAN1_Receive(uint8_t mb, CAN_Msg_t *msg);

#endif