#include <Library/BaseLib.h>
#include <Library/IoLib.h>
#include <Library/PcdLib.h>
#include <Library/TimerLib.h>
#include <Library/PlatformSecLib.h>
#include <Library/MemoryMapHelperLib.h>

//
// MSM8916 MDSS MDP5 (MDSS_BASE = 0x01A00000, MDP = +0x1000)
//
#define MDP_BASE                    0x01A01000
#define MDP_CTL0_FLUSH              (MDP_BASE + 0x01000 + 0x18)

#define SSPP_SRC0_ADDR              0x14
#define SSPP_SRC_YSTRIDE0           0x24
#define SSPP_SRC_FORMAT             0x30
#define SSPP_SRC_UNPACK_PATTERN     0x34

// 32bpp BGRX8888 (PixelBlueGreenRedReserved8BitPerColor):
// C0=G(0), C1=B(1), C2=R(2), C3=A(3) -> memory bytes [B, G, R, X] = 0x03020001
#define MDP5_FORMAT_BGRX8888        0x000236FF
#define MDP5_UNPACK_BGRX8888        0x03020001

STATIC
VOID
SwitchMdssPipeTo32bpp (VOID)
{
  if (FixedPcdGet8 (PcdFrameBufferColorDepth) != 32) {
    return;
  }

  EFI_MEMORY_REGION_DESCRIPTOR FbRegion;
  if (EFI_ERROR (LocateMemoryRegionByName ("Display Reserved", &FbRegion)) || FbRegion.Address == 0) {
    return;
  }

  UINT32 PipeOffsets[] = { 0x14000, 0x16000, 0x04000, 0x24000 }; // RGB0, RGB1, VIG0, DMA0
  UINT32 FlushBits[]   = { BIT3,    BIT4,    BIT0,    BIT11   };
  UINT32 Stride        = FixedPcdGet32 (PcdFrameBufferWidth) * 4;

  for (UINTN i = 0; i < ARRAY_SIZE (PipeOffsets); i++) {
    UINTN  PipeBase = MDP_BASE + PipeOffsets[i];
    UINT32 SrcAddr  = MmioRead32 (PipeBase + SSPP_SRC0_ADDR);
    if (SrcAddr >= (UINT32)FbRegion.Address && SrcAddr < (UINT32)(FbRegion.Address + FbRegion.Length)) {
      MmioWrite32 (PipeBase + SSPP_SRC0_ADDR,          (UINT32)FbRegion.Address);
      MmioWrite32 (PipeBase + SSPP_SRC_YSTRIDE0,       Stride);
      MmioWrite32 (PipeBase + SSPP_SRC_FORMAT,         MDP5_FORMAT_BGRX8888);
      MmioWrite32 (PipeBase + SSPP_SRC_UNPACK_PATTERN, MDP5_UNPACK_BGRX8888);
      MmioWrite32 (MDP_CTL0_FLUSH,                     FlushBits[i]);
      break;
    }
  }
}

//
// MSM8916 GCC USB_HS & ChipIdea EHCI Host Mode (USB_HS_BASE = 0x078D9000)
//
#define GCC_USB_HS_SYSTEM_CBCR      0x01841004
#define GCC_USB_HS_AHB_CBCR         0x01841008
#define GCC_USB_HS_SYSTEM_CMD_RCGR  0x01841010
#define GCC_USB_HS_SYSTEM_CFG_RCGR  0x01841014

#define USB_HS_BASE                 0x078D9000
#define USB_HS_USBCMD               (USB_HS_BASE + 0x140)
#define USB_HS_PORTSC               (USB_HS_BASE + 0x184)
#define USB_HS_USBMODE              (USB_HS_BASE + 0x1A8)

STATIC
VOID
InitUsbHsHostMode (VOID)
{
  // Ensure GCC USB_HS clocks are active (GPLL0 / 10 = 80 MHz)
  MmioWrite32 (GCC_USB_HS_SYSTEM_CFG_RCGR, 0x00000113);
  MmioOr32    (GCC_USB_HS_SYSTEM_CMD_RCGR, BIT0);
  for (UINTN i = 0; i < 10000; i++) {
    if ((MmioRead32 (GCC_USB_HS_SYSTEM_CMD_RCGR) & BIT0) == 0) {
      break;
    }
  }
  MmioOr32 (GCC_USB_HS_AHB_CBCR,    BIT0);
  MmioOr32 (GCC_USB_HS_SYSTEM_CBCR, BIT0);

  // Stop & Reset ChipIdea USB_HS controller, then switch to Host Mode (CM=3)
  MmioAnd32 (USB_HS_USBCMD, ~BIT0);
  MmioOr32  (USB_HS_USBCMD, BIT1);
  for (UINTN i = 0; i < 100000; i++) {
    if ((MmioRead32 (USB_HS_USBCMD) & BIT1) == 0) {
      break;
    }
  }

  MmioWrite32 (USB_HS_USBMODE, 0x00000003); // Host Mode
  MmioOr32    (USB_HS_PORTSC,  BIT12);      // Port Power (PP)
}

//
// FocalTech FT6436/FT5x06 Touchscreen Early Bringup (BLSP1_QUP5 + TLMM)
//
#define GCC_APCS_CLOCK_BRANCH_ENA_VOTE    0x01845004
#define GCC_BLSP1_QUP5_I2C_APPS_CMD_RCGR  0x01806000
#define GCC_BLSP1_QUP5_I2C_APPS_CFG_RCGR  0x01806004
#define GCC_BLSP1_QUP5_I2C_APPS_CBCR      0x01806020

#define TLMM_GPIO_CFG(n)                  (0x01000000 + 0x1000 * (n))
#define TLMM_GPIO_IN_OUT(n)               (0x01000004 + 0x1000 * (n))

STATIC
VOID
InitTouchscreenHardware (VOID)
{
  // 1. Enable GCC clocks for BLSP1 AHB (APCS_CLOCK_BRANCH_ENA_VOTE BIT10)
  //    + BLSP1 QUP5 I2C APPS (19.2 MHz CXO)
  MmioOr32    (GCC_APCS_CLOCK_BRANCH_ENA_VOTE,   BIT10);
  MmioWrite32 (GCC_BLSP1_QUP5_I2C_APPS_CFG_RCGR, 0x00000000);
  MmioOr32    (GCC_BLSP1_QUP5_I2C_APPS_CMD_RCGR, BIT0);
  for (UINTN i = 0; i < 10000; i++) {
    if ((MmioRead32 (GCC_BLSP1_QUP5_I2C_APPS_CMD_RCGR) & BIT0) == 0) {
      break;
    }
  }
  MmioOr32 (GCC_BLSP1_QUP5_I2C_APPS_CBCR, BIT0);

  // 2. Configure TLMM Pinmux (wt88047):
  //    - GPIO 18 & 19: Function 2 (blsp_i2c5), 2 mA, No-Pull (0x08)
  //    - GPIO 13 (Touch INT): Function 0 (gpio), Input, Pull-Up (0x03)
  //    - GPIO 12 (Touch RST): Function 0 (gpio), Output Enable (0x200), High (BIT1)
  MmioWrite32 (TLMM_GPIO_CFG (18),    0x00000008);
  MmioWrite32 (TLMM_GPIO_CFG (19),    0x00000008);
  MmioWrite32 (TLMM_GPIO_CFG (13),    0x00000003);
  MmioWrite32 (TLMM_GPIO_CFG (12),    0x00000200);
  MmioWrite32 (TLMM_GPIO_IN_OUT (12), BIT1);
}

VOID
PlatformInitialize (VOID)
{
  SwitchMdssPipeTo32bpp ();
  InitUsbHsHostMode ();
  InitTouchscreenHardware ();
}
