##
#  Copyright (c) 2011 - 2022, ARM Limited. All rights reserved.
#  Copyright (c) 2014, Linaro Limited. All rights reserved.
#  Copyright (c) 2015 - 2020, Intel Corporation. All rights reserved.
#  Copyright (c) 2018, Bingxing Wang. All rights reserved.
#  Copyright (c) Microsoft Corporation.
#
#  SPDX-License-Identifier: BSD-2-Clause-Patent
#
#  MSM8917 (Snapdragon 425) - LK based Boot Chain (SBL1 -> LK/aboot), no XBL DXEs.
#  Uses only Open Source SiliciumPkg Components.
##

[Defines]
  #
  # Timer
  #
  USE_PHYSICAL_TIMER                         = 1

!include SiliciumPkg/SiliciumPkg.dsc.inc

[BuildOptions]
  *_*_AARCH64_CC_FLAGS = -march=armv8-a+crc+crypto -D HAS_ACTLR_EL1_UNIMPLEMENTED_ERRATA=1 -D HAS_AMCNTENSET0_EL0_UNIMPLEMENTED_ERRATA=0 -D HAS_GIC_V3_WITHOUT_IRM_FLAG_SUPPORT_ERRATA=0 -D HAS_PSCI_MEMPROTECT_FAILING_ERRATA=1

[PcdsFixedAtBuild]
  #
  # ACPI
  #
  gEfiMdeModulePkgTokenSpaceGuid.PcdAcpiDefaultOemId|"QCOM  "
  gEfiMdeModulePkgTokenSpaceGuid.PcdAcpiDefaultOemTableId|0x2037313938575351          # "QSW8917 "
  gEfiMdeModulePkgTokenSpaceGuid.PcdAcpiDefaultOemRevision|0x8917

  #
  # CPU (4x Cortex-A53, single Cluster)
  #
  gArmPlatformTokenSpaceGuid.PcdCoreCount|4
  gArmPlatformTokenSpaceGuid.PcdClusterCount|1

  #
  # GIC (QGIC2 / GICv2)
  #
  gArmTokenSpaceGuid.PcdGicDistributorBase|0x0B000000
  gArmTokenSpaceGuid.PcdGicInterruptInterfaceBase|0x0B002000

  #
  # Arch Timer (DT: <1 2>, <1 3>, <1 4>, <1 1> -> PPI 2/3/4/1)
  #
  gArmTokenSpaceGuid.PcdArmArchTimerSecIntrNum|18
  gArmTokenSpaceGuid.PcdArmArchTimerIntrNum|19
  gArmTokenSpaceGuid.PcdArmArchTimerVirtIntrNum|20
  gArmTokenSpaceGuid.PcdArmArchTimerHypIntrNum|17

  #
  # SMBIOS
  #
  gSiliciumPkgTokenSpaceGuid.PcdSmbiosProcessorModel|"Snapdragon (TM) 425 @ 1.40 GHz"
  gSiliciumPkgTokenSpaceGuid.PcdSmbiosProcessorPartNumber|"MSM8917"

[LibraryClasses]
  #
  # SEC Libraries
  #
  PlatformSecLib|MSM8917Pkg/Library/PlatformSecLib/PlatformSecLib.inf

  #
  # Memory Libraries
  #
  IoMmuLib|MdeModulePkg/Library/IoMmuLibNull/IoMmuLibNull.inf

  #
  # BDS / Winload Errata Patches (disabled for Legacy 22000.1 bringup)
  #
  ErrataPatchesLib|SiliciumNullPkg/Library/ErrataPatchesLibNull/ErrataPatchesLibNull.inf

[Components]
  #
  # Storage Drivers
  #
  MSM8917Pkg/Drivers/QcomSdhciDxe/QcomSdhciDxe.inf
