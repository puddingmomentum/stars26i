// Reconstructed Game Engine State Definitions
#define TRAIT_PRIMARY_MASK 0x3FF0
#define TRAIT_FLAG_ADVANTAGE_A 0x0040
#define TRAIT_FLAG_ADVANTAGE_B 0x0200
#define TRAIT_FLAG_ADVANTAGE_C 0x0800

// Global State Structures (formerly DAT_1110_xxxx)
typedef struct {
  WORD wRaceTraitsMask;    // DAT_1110_055e
  WORD wPrimaryAdvFlags;   // DAT_1110_4c76
  WORD wSecondaryAdvFlags; // DAT_1110_54ec
  WORD wTertiaryAdvFlags;  // DAT_1110_538e
  HWND hRaceWizardWnd;     // DAT_1110_0150
  BYTE bNeedsRedraw;       // DAT_1110_0794
} RaceState;

extern RaceState g_RaceState;

/**
 * HandleRaceWizardCommand - Process selections within the Race Creation Wizard.
 *
 * @param wCommandID - The Trait or Control ID being activated.
 * @param bEnableState - Non-zero if enabling/selecting, 0 if disabling.
 */
void __pascal HandleRaceWizardCommand(WORD wCommandID, BOOL bEnableState) {
  WORD wBitFlag = 0;

  // Mark global state active
  g_RaceState.bNeedsRedraw |= 0x40;

  switch (wCommandID) {
  // Primary Race Archetype Selectors (0 to 5)
  case 0:
  case 1:
  case 2:
  case 3:
  case 4:
  case 5:
    if (!bEnableState)
      return;

    // Clear current primary archetype and set new index
    g_RaceState.wRaceTraitsMask =
        (g_RaceState.wRaceTraitsMask & TRAIT_PRIMARY_MASK) | wCommandID;
    break;

  // Simple Trait Toggles
  case 6:
    wBitFlag = 0x0010;
    break;
  case 7:
    wBitFlag = 0x0020;
    break;
  case 9:
    wBitFlag = 0x0080;
    break;
  case 10:
    wBitFlag = 0x0100;
    break;
  case 11:
    wBitFlag = 0x0400;
    break;
  case 12:
    wBitFlag = 0x0200;
    break;
  case 17:
    wBitFlag = 0x1000;
    break;

  // Interactive Popup Menu: Primary Racial Advantage
  case 8: {
    POINT ptCursor;
    GetCursorPos(&ptCursor);
    ScreenToClient(g_RaceState.hRaceWizardWnd, &ptCursor);

    // Display selection menu at mouse coordinates (Returns selected index)
    int nSelectedIndex =
        DisplayTraitPopupMenu(g_RaceState.hRaceWizardWnd, ptCursor);
    if (nSelectedIndex == -1)
      return;

    // Update sub-trait flags
    if (nSelectedIndex < 3) {
      g_RaceState.wPrimaryAdvFlags = (nSelectedIndex == 0) ? 0x000F : 0x0000;
    } else {
      g_RaceState.wPrimaryAdvFlags ^= (1 << (nSelectedIndex - 3));
    }

    // Sync with master trait mask
    if (g_RaceState.wPrimaryAdvFlags == 0) {
      g_RaceState.wRaceTraitsMask &= ~TRAIT_FLAG_ADVANTAGE_A;
    } else {
      g_RaceState.wRaceTraitsMask |= TRAIT_FLAG_ADVANTAGE_A;
    }

    InvalidateRect(g_RaceState.hRaceWizardWnd, NULL, TRUE);
    break;
  }

  default:
    return;
  }

  // Apply simple bitwise trait setting
  if (wBitFlag != 0) {
    if (bEnableState) {
      g_RaceState.wRaceTraitsMask |= wBitFlag;
    } else {
      g_RaceState.wRaceTraitsMask &= ~wBitFlag;
    }
  }

  // Trigger window redraw to update UI controls & PRT/LRT point costs
  if (wCommandID != 6) {
    InvalidateRect(g_RaceState.hRaceWizardWnd, NULL, TRUE);
  }
}
