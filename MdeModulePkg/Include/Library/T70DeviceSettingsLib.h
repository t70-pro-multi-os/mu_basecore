// SPDX-License-Identifier: BSD-2-Clause-Patent
#pragma once

#include <Protocol/HiiConfigAccess.h>

// Outside Device Manager's dynamic driver and network question ranges.
#define T70_LTE_RADIO_ID   0x10F1
#define T70_GPU_MEMORY_ID  0x10F2

VOID
T70AppendDeviceSettings (
  IN EFI_HII_HANDLE  Hii,
  IN VOID            *OpCodes
  );

EFI_STATUS
T70DeviceSettingCallback (
  IN EFI_BROWSER_ACTION  Action,
  IN EFI_QUESTION_ID     QuestionId,
  IN UINT8               Type,
  IN EFI_IFR_TYPE_VALUE  *Value
  );
