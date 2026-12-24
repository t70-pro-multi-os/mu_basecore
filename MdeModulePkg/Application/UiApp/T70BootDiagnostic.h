// SPDX-License-Identifier: BSD-2-Clause-Patent
#ifndef T70_DISABLE_MODEM
#ifndef T70_MODEM_RADIO_POLICY_H
#define T70_MODEM_RADIO_POLICY_H
#define T70_MODEM_RADIO_POLICY_VARIABLE L"T70ModemRadioOn"
#define T70_MODEM_RADIO_ON 1U
#define T70_MODEM_RADIO_OFF 0U
#define T70_MODEM_RADIO_POLICY_ATTRIBUTES (EFI_VARIABLE_NON_VOLATILE | EFI_VARIABLE_BOOTSERVICE_ACCESS | EFI_VARIABLE_RUNTIME_ACCESS)
#define T70_MODEM_RADIO_QUESTION_ID 0x10F1U
STATIC EFI_GUID gT70ModemRadioPolicyGuid = {0xe70b6f9a,0x6f2c,0x4d1e,{0x9b,0x63,0x58,0x30,0x70,0x72,0x6f,0x31}};
#endif

STATIC UINT8 ReadT70ModemRadio (VOID)
{
  UINT8 On = T70_MODEM_RADIO_ON;
  UINTN Size = sizeof (On);
  UINT32 Attributes;
  EFI_STATUS Status = gRT->GetVariable (T70_MODEM_RADIO_POLICY_VARIABLE,
                        &gT70ModemRadioPolicyGuid, &Attributes, &Size, &On);
  return (!EFI_ERROR (Status) && Size == sizeof (On) && On == T70_MODEM_RADIO_OFF)
         ? T70_MODEM_RADIO_OFF : T70_MODEM_RADIO_ON;
}

STATIC EFI_STATUS SetT70ModemRadio (UINT8 On)
{
  return gRT->SetVariable (T70_MODEM_RADIO_POLICY_VARIABLE, &gT70ModemRadioPolicyGuid,
           T70_MODEM_RADIO_POLICY_ATTRIBUTES, sizeof (On), &On);
}

STATIC VOID
AppendT70ModemRadioSetting (EFI_HII_HANDLE Hii, VOID *OpCodes)
{
  CHAR16 Prompt[40];
  UINT8 On = ReadT70ModemRadio ();
  UnicodeSPrint (Prompt, sizeof (Prompt), L"LTE radio: %s (press Enter to toggle)",
                 On ? L"On" : L"Off");
  HiiCreateActionOpCode (OpCodes, T70_MODEM_RADIO_QUESTION_ID,
      HiiSetString (Hii, 0, Prompt, NULL),
      HiiSetString (Hii, 0, L"Controls LTE RF when Windows MtkMdm starts.", NULL),
      EFI_IFR_FLAG_CALLBACK, 0);
}
#endif

// SPDX-License-Identifier: BSD-2-Clause-Patent
// Included only by the T70 FrontPage. Read-only boot diagnostics and LTE radio setting.
STATIC EFI_STRING_ID mT70DiagnosticTokens[6];

STATIC VOID
ResetT70DiagnosticStrings (VOID)
{
  ZeroMem (mT70DiagnosticTokens, sizeof (mT70DiagnosticTokens));
}

STATIC VOID
AppendT70BootDiagnostic (EFI_HII_HANDLE Hii, VOID *OpCodes)
{
  UINT32 Values[5];
  CHAR16 Lines[6][20] = {
    L"T70 D1 (snapshot)", L"I=0000", L"O=0000", L"F=0000",
    L"P=00000000", L"E=00000000"
  };
  CONST CHAR16 Hex[] = L"0123456789ABCDEF";
  CONST UINTN Offsets[5] = {0x818, 0x81c, 0x82c, 0x840, 0x844};
  UINT32 Sequence;
  if (Hii == NULL || OpCodes == NULL ||
      MmioRead64 (0x43F7F000) != 0x0000000148303754ULL ||
      MmioRead64 (0x43F7F800) != 0x000000074C443754ULL ||
      MmioRead32 (0x43F7F808) != 0x43F7F060U ||
      MmioRead32 (0x43F7F80C) != 0) return;
  Sequence = MmioRead32 (0x43F7F814);
  for (UINTN Index = 0; Index < 5; Index++)
    Values[Index] = MmioRead32 (0x43F7F000 + Offsets[Index]);
  MemoryFence ();
  if (MmioRead64 (0x43F7F800) != 0x000000074C443754ULL ||
      MmioRead32 (0x43F7F814) != Sequence) return;
  for (UINTN Index = 0; Index < 5; Index++) {
    UINTN Digits = Index < 3 ? 4 : 8;
    UINT32 Value = Index < 3 ? MIN (Values[Index], 0xffffU) : Values[Index];
    while (Digits != 0) {
      Lines[Index + 1][2 + --Digits] = Hex[Value & 15U];
      Value >>= 4;
    }
  }
  // Reuse package-owned strings on form refresh. Failed updates omit the
  // diagnostic rather than showing a mix of fresh and stale fields.
  for (UINTN Index = 0; Index < 6; Index++) {
    EFI_STRING_ID Token = HiiSetString (Hii, mT70DiagnosticTokens[Index], Lines[Index], NULL);
    if (Token == 0) return;
    mT70DiagnosticTokens[Index] = Token;
  }
  for (UINTN Index = 0; Index < 6; Index++)
    if (HiiCreateTextOpCode (OpCodes, mT70DiagnosticTokens[Index], 0, 0) == NULL) return;
}
