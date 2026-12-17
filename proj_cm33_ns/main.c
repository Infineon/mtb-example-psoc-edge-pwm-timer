/*******************************************************************************
* File Name:   main.c
*
* Description: This is the source code for the TCPWM TIMER routine for 
*              non-secure application running on CM33 CPU.
*
* Related Document: See README.md
*
********************************************************************************
(c) 2023-2026, Infineon Technologies AG, or an affiliate of Infineon
Technologies AG. All rights reserved.
This software, associated documentation and materials ("Software") is
owned by Infineon Technologies AG or one of its affiliates ("Infineon")
and is protected by and subject to worldwide patent protection, worldwide
copyright laws, and international treaty provisions. Therefore, you may use
this Software only as provided in the license agreement accompanying the
software package from which you obtained this Software. If no license
agreement applies, then any use, reproduction, modification, translation, or
compilation of this Software is prohibited without the express written
permission of Infineon.

Disclaimer: UNLESS OTHERWISE EXPRESSLY AGREED WITH INFINEON, THIS SOFTWARE
IS PROVIDED AS-IS, WITH NO WARRANTY OF ANY KIND, EXPRESS OR IMPLIED,
INCLUDING, BUT NOT LIMITED TO, ALL WARRANTIES OF NON-INFRINGEMENT OF
THIRD-PARTY RIGHTS AND IMPLIED WARRANTIES SUCH AS WARRANTIES OF FITNESS FOR A
SPECIFIC USE/PURPOSE OR MERCHANTABILITY.
Infineon reserves the right to make changes to the Software without notice.
You are responsible for properly designing, programming, and testing the
functionality and safety of your intended application of the Software, as
well as complying with any legal requirements related to its use. Infineon
does not guarantee that the Software will be free from intrusion, data theft
or loss, or other breaches ("Security Breaches"), and Infineon shall have
no liability arising out of any Security Breaches. Unless otherwise
explicitly approved by Infineon, the Software may not be used in any
application where a failure of the Product or any consequences of the use
thereof can reasonably be expected to result in personal injury.
*******************************************************************************/

/*******************************************************************************
* Header Files
*******************************************************************************/
#include "cybsp.h"

/*******************************************************************************
* Macros
*******************************************************************************/
#define TIMER_INT_PRIORITY                (3U)
#define BIT_MASK_CHECK                    (0U)

/* The timeout value in microsecond used to wait for core to be booted */
#define CM55_BOOT_WAIT_TIME_USEC          (10U)

/* App boot address for CM55 project */
#define CM55_APP_BOOT_ADDR          (CYMEM_CM33_0_m55_nvm_START + \
                                        CYBSP_MCUBOOT_HEADER_SIZE)

/*******************************************************************************
* Global Variables
*******************************************************************************/
cy_stc_sysint_t timer_irq_cfg =
{
    .intrSrc = CYBSP_GENERAL_PURPOSE_TIMER_IRQ,
    .intrPriority = TIMER_INT_PRIORITY
};

/*******************************************************************************
* Function Name: timer_isr
********************************************************************************
* Summary:
*  This is the timer interrupt callback function.
*
* Parameters:
*  void
*
* Return:
*  void
*
*******************************************************************************/
static void timer_isr(void)
{
    uint32_t interrupts = Cy_TCPWM_GetInterruptStatusMasked(CYBSP_GENERAL_PURPOSE_TIMER_HW, 
                                                            CYBSP_GENERAL_PURPOSE_TIMER_NUM);

    Cy_TCPWM_ClearInterrupt(CYBSP_GENERAL_PURPOSE_TIMER_HW, 
                            CYBSP_GENERAL_PURPOSE_TIMER_NUM, interrupts);

    /* Check for Terminal Count event */
    if (BIT_MASK_CHECK != (CY_TCPWM_INT_ON_TC & interrupts))
    {
        /* Toggle LED state */
        Cy_GPIO_Inv(CYBSP_USER_LED_PORT, CYBSP_USER_LED_PIN);
    } 
}

/*******************************************************************************
* Function Name: main
********************************************************************************
* Summary:
*  This is the main function of the CM33 non-secure application. 
* 
*  It sets up the TCPWM counter to operate in a mode that triggers 
*  an interrupt once every second. Upon each interrupt, the USER LED
*  is toggled.
*
* Parameters:
*  void
*
* Return:
*  int
*
*******************************************************************************/
int main(void)
{
    cy_rslt_t result;

    /* Initialize the device and board peripherals. */
    result = cybsp_init();

    /* Board initialization failed. Stop program execution. */
    if (CY_RSLT_SUCCESS != result)
    {
        CY_ASSERT(0);
    }

    /* Enable global interrupts */
    __enable_irq();

    /* Enable CM55. */
    /* CM55_APP_BOOT_ADDR must be updated if CM55 memory layout is changed.*/
    Cy_SysEnableCM55(MXCM55, CM55_APP_BOOT_ADDR, CM55_BOOT_WAIT_TIME_USEC);

    /* Initialze TCPWM block with required timer configuration */
    if (CY_TCPWM_SUCCESS != Cy_TCPWM_Counter_Init(CYBSP_GENERAL_PURPOSE_TIMER_HW, 
                                                  CYBSP_GENERAL_PURPOSE_TIMER_NUM, 
                                                  &CYBSP_GENERAL_PURPOSE_TIMER_config))
    {
        CY_ASSERT(0);
    }

    /* Set the interrupt line for COUNTER_HW */
    if (CY_SYSINT_SUCCESS != Cy_SysInt_Init(&timer_irq_cfg, &timer_isr))
    {
        CY_ASSERT(0);
    }

    /* Enable system Interrupt */
    NVIC_EnableIRQ(CYBSP_GENERAL_PURPOSE_TIMER_IRQ);

    /* Enable the initialized counter */
    Cy_TCPWM_Counter_Enable(CYBSP_GENERAL_PURPOSE_TIMER_HW, 
                            CYBSP_GENERAL_PURPOSE_TIMER_NUM);

    /* Start the counter */
    Cy_TCPWM_TriggerStart_Single(CYBSP_GENERAL_PURPOSE_TIMER_HW, 
                                 CYBSP_GENERAL_PURPOSE_TIMER_NUM);

    for (;;)
    {
        /* Put CPU to Sleep mode */
        Cy_SysPm_CpuEnterSleep(CY_SYSPM_WAIT_FOR_INTERRUPT);
    }
}

/* [] END OF FILE */