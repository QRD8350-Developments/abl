/* Copyright (c) 2016-2020, The Linux Foundation. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are
 * met:
 * * Redistributions of source code must retain the above copyright
 *  notice, this list of conditions and the following disclaimer.
 *  * Redistributions in binary form must reproduce the above
 * copyright notice, this list of conditions and the following
 * disclaimer in the documentation and/or other materials provided
 *  with the distribution.
 *   * Neither the name of The Linux Foundation nor the names of its
 * contributors may be used to endorse or promote products derived
 * from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED "AS IS" AND ANY EXPRESS OR IMPLIED
 * WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF
 * MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NON-INFRINGEMENT
 * ARE DISCLAIMED.  IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS
 * BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR
 * BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
 * WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE
 * OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN
 * IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */
#include "AutoGen.h"
#include <Library/BaseLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/DebugLib.h>
#include <Library/DeviceInfo.h>
#include <Library/DrawUI.h>
#include <Library/FastbootMenu.h>
#include <Library/MemoryAllocationLib.h>
#include <Library/MenuKeysDetection.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/UpdateDeviceTree.h>
#include <Library/BootLinux.h>
#include <Protocol/EFIVerifiedBoot.h>
#include <Uefi.h>

STATIC OPTION_MENU_INFO gMenuInfo;

#define OPTIONS_COUNT_DEVELOPER_MODE 2
#define FASTBOOT_KEY_BUTTON_HEIGHT 110
#define FASTBOOT_INFO_X 76
#define FASTBOOT_INFO_ROW 50
#define FASTBOOT_INFO_FONT_SIZE 40
/* Bottom edge of both DEVICE STATE strings in the 40 px Medium bitmap. */
#define FASTBOOT_STATE_INK_BOTTOM 32
#define FASTBOOT_TITLE_TO_INFO 108

STATIC MENU_MSG_INFO mFastbootOptionTitle[] = {
    {{"Start"},
     BIG_FACTOR,
     BGR_GREEN,
     BGR_BLACK,
     OPTION_ITEM,
     0,
     RESTART},
    {{"Restart bootloader"},
     BIG_FACTOR,
     BGR_RED,
     BGR_BLACK,
     OPTION_ITEM,
     0,
     FASTBOOT},
    {{"Recovery mode"},
     BIG_FACTOR,
     BGR_RED,
     BGR_BLACK,
     OPTION_ITEM,
     0,
     RECOVER},
    {{"Power off"},
     BIG_FACTOR,
     BGR_WHITE,
     BGR_BLACK,
     OPTION_ITEM,
     0,
     POWEROFF},
    {{"Boot to FFBM"},
     BIG_FACTOR,
     BGR_YELLOW,
     BGR_BLACK,
     OPTION_ITEM,
     0,
     FFBM},
    {{"Boot to QMMI"},
     BIG_FACTOR,
     BGR_YELLOW,
     BGR_BLACK,
     OPTION_ITEM,
     0,
     QMMI},
    {{"EDL"},
     BIG_FACTOR,
     BGR_ORANGE,
     BGR_BLACK,
     OPTION_ITEM,
     0,
     REBOOTEDL},
    /* Developer mode options */
    {{"Activate slot _a"},
     BIG_FACTOR,
     BGR_BLUE,
     BGR_BLACK,
     OPTION_ITEM,
     0,
     SET_ACTIVE_SLOT_A},
    {{"Activate slot _b"},
     BIG_FACTOR,
     BGR_BLUE,
     BGR_BLACK,
     OPTION_ITEM,
     0,
     SET_ACTIVE_SLOT_B},
};

#define FASTBOOT_MSG_INDEX_HEADER                  0
#define FASTBOOT_MSG_INDEX_FASTBOOT                1
#define FASTBOOT_MSG_INDEX_BUILD_TIME              2
#define FASTBOOT_MSG_INDEX_CURRENT_SLOT            3
#define FASTBOOT_MSG_INDEX_PRODUCT_NAME            4
#define FASTBOOT_MSG_INDEX_PRODUCT_MODEL           5
#define FASTBOOT_MSG_INDEX_VARIANT                 6
#define FASTBOOT_MSG_INDEX_BOOTLOADER_VERSION      7
#define FASTBOOT_MSG_INDEX_BASEBAND_VERSION        8
#define FASTBOOT_MSG_INDEX_SERIAL_NUMBER           9
#define FASTBOOT_MSG_INDEX_SECURE_BOOT            10
#define FASTBOOT_MSG_INDEX_DEVICE_STATE_UNLOCKED  11
#define FASTBOOT_MSG_INDEX_DEVICE_STATE_LOCKED    12
#define FASTBOOT_MSG_INDEX_DEVELOPER              13

STATIC MENU_MSG_INFO mFastbootCommonMsgInfo[] = {
    {{""},
     COMMON_FACTOR,
     BGR_WHITE,
     BGR_BLACK,
     COMMON,
     0,
     NOACTION},
    {{"Fastboot Mode"},
     COMMON_FACTOR,
       BGR_PIXEL_RED,
     BGR_BLACK,
     COMMON,
     0,
     NOACTION},
    {{"BUILD_TIME - "},
     COMMON_FACTOR,
      BGR_WHITE,
     BGR_BLACK,
     COMMON,
     0,
     NOACTION},
    {{"CURRENT_SLOT - "},
     COMMON_FACTOR,
      BGR_PIXEL_CYAN,
     BGR_BLACK,
     COMMON,
     0,
     NOACTION},
    {{"PRODUCT_NAME - "},
     COMMON_FACTOR,
     BGR_WHITE,
     BGR_BLACK,
     COMMON,
     0,
     NOACTION},
    {{"PRODUCT_MODEL - "},
     COMMON_FACTOR,
     BGR_WHITE,
     BGR_BLACK,
     COMMON,
     0,
     NOACTION},
    {{"VARIANT - "},
     COMMON_FACTOR,
     BGR_WHITE,
     BGR_BLACK,
     COMMON,
     0,
     NOACTION},
    {{"BOOTLOADER VERSION - "},
     COMMON_FACTOR,
     BGR_WHITE,
     BGR_BLACK,
     COMMON,
     0,
     NOACTION},
    {{"BASEBAND VERSION - "},
     COMMON_FACTOR,
     BGR_WHITE,
     BGR_BLACK,
     COMMON,
     0,
     NOACTION},
    {{"SERIAL NUMBER - "},
     COMMON_FACTOR,
     BGR_WHITE,
     BGR_BLACK,
     COMMON,
     0,
     NOACTION},
    {{"SECURE BOOT - "},
     COMMON_FACTOR,
     BGR_WHITE,
     BGR_BLACK,
     COMMON,
     0,
     NOACTION},
    {{"DEVICE STATE - unlocked"},
     COMMON_FACTOR,
       BGR_PIXEL_YELLOW,
     BGR_BLACK,
     COMMON,
     0,
     NOACTION},
    {{"DEVICE STATE - locked"},
     COMMON_FACTOR,
     BGR_GREEN,
     BGR_BLACK,
     COMMON,
     0,
     NOACTION},
    {{"\n"},
     COMMON_FACTOR,
     BGR_GREEN_DARK,
     BGR_BLACK,
     COMMON,
     0,
     NOACTION},
};

STATIC CONST CHAR8 ABL_ENG_LOGO[][MAX_RSP_SIZE] = {
"  __ \n"
"|/  | \n"
"|   | ___ \n"
"|   )|___)(  ) \n"
"|__/ |__   |/ \n"
};

/**
  Update the fastboot option item
  @param[in] OptionItem  The new fastboot option item
  @param[out] pLocation  The pointer of the location
  @retval EFI_SUCCESS	 The entry point is executed successfully.
  @retval other		 Some error occurs when executing this entry point.
 **/
EFI_STATUS
UpdateFastbootOptionItem (UINT32 OptionItem, UINT32 *pLocation)
{
  UINT32 ScreenHeight = GetResolutionHeight ();

  if (OptionItem >= ARRAY_SIZE (mFastbootOptionTitle))
    return EFI_INVALID_PARAMETER;
  /* Measured key centers: 14.5, 28, and 41.5 mm below the display top,
   * on a 145 mm active display. DrawFastbootKeyHints takes top edges.
   */
  DrawFastbootKeyHints (ScreenHeight * 29 / 290 - 9,
                        ScreenHeight * 56 / 290 - 9,
                        ScreenHeight * 83 / 290 -
                            FASTBOOT_KEY_BUTTON_HEIGHT / 2,
                        FASTBOOT_KEY_BUTTON_HEIGHT,
                         mFastbootOptionTitle[OptionItem].Msg,
                         OptionItem == 0 ? BGR_GREEN : BGR_WHITE);
  if (pLocation != NULL) {
    Slot BootSlot = GetCurrentSlotSuffix ();
    /* From BUILD_TIME through the single visible DEVICE STATE row. */
    UINT32 Rows = BootSlot.Suffix[0] ? 10 : 9;
    UINT32 Reserved = FASTBOOT_INFO_X + (Rows - 1) * FASTBOOT_INFO_ROW +
                      FASTBOOT_STATE_INK_BOTTOM;

    *pLocation = ScreenHeight > Reserved + FASTBOOT_TITLE_TO_INFO ?
                 ScreenHeight - Reserved : FASTBOOT_TITLE_TO_INFO;
  }

  return EFI_SUCCESS;
}

/**
  Draw the fastboot menu
  @param[out] OptionMenuInfo  Fastboot option info
  @retval     EFI_SUCCESS     The entry point is executed successfully.
  @retval     other           Some error occurs when executing this entry point.
 **/
STATIC EFI_STATUS
FastbootMenuShowScreen (OPTION_MENU_INFO *OptionMenuInfo)
{
  EFI_STATUS Status = EFI_SUCCESS;
  UINT32 Location = 0;
  UINT32 OptionItem = 0;
  UINT32 OptionItemCount = 0;
  UINT32 i = 0;
  UINT32 j = 0;
  CHAR8 StrTemp[MAX_RSP_SIZE] = "";
  CHAR8 StrTemp1[MAX_RSP_SIZE] = "";
  CHAR8 VersionTemp[MAX_VERSION_LEN] = "";
  CHAR8 SlotSuffixAscii[MAX_SLOT_SUFFIX_SZ] = "";
  Slot BootSlot;

  ZeroMem (&OptionMenuInfo->Info, sizeof (MENU_OPTION_ITEM_INFO));

  /* Update fastboot option title */
  OptionMenuInfo->Info.MsgInfo = mFastbootOptionTitle;
  for (i = 0; i < ARRAY_SIZE (mFastbootOptionTitle); i++) {
    OptionMenuInfo->Info.OptionItems[i] = i;
  }
  OptionItem =
      OptionMenuInfo->Info.OptionItems[OptionMenuInfo->Info.OptionIndex];
  Status = UpdateFastbootOptionItem (OptionItem, &Location);
  if (Status != EFI_SUCCESS)
    return Status;

  /* Update fastboot common message */
  for (i = 0; i < ARRAY_SIZE (mFastbootCommonMsgInfo); i++) {
    switch (i) {
    case FASTBOOT_MSG_INDEX_HEADER:
      continue;
    case FASTBOOT_MSG_INDEX_FASTBOOT:
      mFastbootCommonMsgInfo[i].Location = Location - FASTBOOT_TITLE_TO_INFO;
      Status = DrawFastbootText (&mFastbootCommonMsgInfo[i], FASTBOOT_INFO_X, 50);
      if (EFI_ERROR (Status))
        return Status;
      DrawFastbootWarningIcon (Location - FASTBOOT_TITLE_TO_INFO -
                               MIN (Location - FASTBOOT_TITLE_TO_INFO,
                                    GetResolutionHeight () * 7 / 300));
      continue;
    case FASTBOOT_MSG_INDEX_BUILD_TIME:
      /* Get build time */
      AsciiStrnCatS (mFastbootCommonMsgInfo[i].Msg,
        sizeof (mFastbootCommonMsgInfo[i].Msg), BUILD_TIME,
        AsciiStrLen (BUILD_TIME));
      break;
    case FASTBOOT_MSG_INDEX_CURRENT_SLOT:
      /* Get current slot */
      BootSlot = GetCurrentSlotSuffix();
      if (!BootSlot.Suffix[0])
        continue;
      UnicodeStrToAsciiStr(BootSlot.Suffix, SlotSuffixAscii);
      AsciiStrnCatS (mFastbootCommonMsgInfo[i].Msg,
                     sizeof (mFastbootCommonMsgInfo[i].Msg), SlotSuffixAscii,
                     sizeof (SlotSuffixAscii));
      break;
    case FASTBOOT_MSG_INDEX_PRODUCT_NAME:
      /* Get product name */
      AsciiStrnCatS (mFastbootCommonMsgInfo[i].Msg,
        sizeof (mFastbootCommonMsgInfo[i].Msg), PRODUCT_NAME,
        AsciiStrLen (PRODUCT_NAME));
      break;
    case FASTBOOT_MSG_INDEX_PRODUCT_MODEL:
      /* Get product model */
      AsciiStrnCatS (mFastbootCommonMsgInfo[i].Msg,
        sizeof (mFastbootCommonMsgInfo[i].Msg), PRODUCT_MODEL,
        AsciiStrLen (PRODUCT_MODEL));
      break;
    case FASTBOOT_MSG_INDEX_VARIANT:
      /* Get variant value */
      BoardHwPlatformName (StrTemp, sizeof (StrTemp));
      GetRootDeviceType (StrTemp1, sizeof (StrTemp1));

      AsciiStrnCatS (mFastbootCommonMsgInfo[i].Msg,
                     sizeof (mFastbootCommonMsgInfo[i].Msg), StrTemp,
                     sizeof (StrTemp));
      AsciiStrnCatS (mFastbootCommonMsgInfo[i].Msg,
                     sizeof (mFastbootCommonMsgInfo[i].Msg), " ",
                     AsciiStrLen (" "));
      AsciiStrnCatS (mFastbootCommonMsgInfo[i].Msg,
                     sizeof (mFastbootCommonMsgInfo[i].Msg), StrTemp1,
                     sizeof (StrTemp1));
      break;
    case FASTBOOT_MSG_INDEX_BOOTLOADER_VERSION:
      /* Get bootloader version */
      GetBootloaderVersion (VersionTemp, sizeof (VersionTemp));
      AsciiStrnCatS (mFastbootCommonMsgInfo[i].Msg,
                     sizeof (mFastbootCommonMsgInfo[i].Msg), VersionTemp,
                     sizeof (VersionTemp));
      break;
    case FASTBOOT_MSG_INDEX_BASEBAND_VERSION:
      /* Get baseband version */
      ZeroMem (VersionTemp, sizeof (VersionTemp));
      GetRadioVersion (VersionTemp, sizeof (VersionTemp));
      AsciiStrnCatS (mFastbootCommonMsgInfo[i].Msg,
                     sizeof (mFastbootCommonMsgInfo[i].Msg), VersionTemp,
                     sizeof (VersionTemp));
      break;
    case FASTBOOT_MSG_INDEX_SERIAL_NUMBER:
      /* Get serial number */
      ZeroMem (StrTemp, sizeof (StrTemp));
      BoardSerialNum (StrTemp, MAX_RSP_SIZE);
      AsciiStrnCatS (mFastbootCommonMsgInfo[i].Msg,
                     sizeof (mFastbootCommonMsgInfo[i].Msg), StrTemp,
                     sizeof (StrTemp));
      break;
    case FASTBOOT_MSG_INDEX_SECURE_BOOT:
      /* Get secure boot value */
      mFastbootCommonMsgInfo[i].FgColor =
          IsSecureBootEnabled () ? BGR_WHITE : BGR_PIXEL_RED;
      AsciiStrnCatS (
          mFastbootCommonMsgInfo[i].Msg, sizeof (mFastbootCommonMsgInfo[i].Msg),
          IsSecureBootEnabled () ? "yes" : "no",
          IsSecureBootEnabled () ? AsciiStrLen ("yes") : AsciiStrLen ("no"));
      break;
    case FASTBOOT_MSG_INDEX_DEVICE_STATE_UNLOCKED:
      /* Get device status, only show when unlocked */
      if (!IsUnlocked ())
        continue;
      break;
    case FASTBOOT_MSG_INDEX_DEVICE_STATE_LOCKED:
      /* Get device status, only show when locked */
      if (IsUnlocked ())
        continue;
      break;
    case FASTBOOT_MSG_INDEX_DEVELOPER:
      if (!IsDeveloperModeEnabled ())
        continue;

      for (j = 0; j < ARRAY_SIZE (ABL_ENG_LOGO); j++) {
        AsciiStrnCatS (
            mFastbootCommonMsgInfo[i].Msg, sizeof (mFastbootCommonMsgInfo[i].Msg),
            ABL_ENG_LOGO[j], sizeof (ABL_ENG_LOGO[j]));
      }
      break;
    }

    mFastbootCommonMsgInfo[i].Location = Location;
    Status = DrawFastbootText (&mFastbootCommonMsgInfo[i], FASTBOOT_INFO_X,
                               FASTBOOT_INFO_FONT_SIZE);
    if (Status != EFI_SUCCESS)
      return Status;
    Location += FASTBOOT_INFO_ROW;
  }

  OptionMenuInfo->Info.MenuType = DISPLAY_MENU_FASTBOOT;

  OptionItemCount = ARRAY_SIZE (mFastbootOptionTitle);
  if (!IsDeveloperModeEnabled ())
    OptionItemCount -= OPTIONS_COUNT_DEVELOPER_MODE;
  OptionMenuInfo->Info.OptionNum = OptionItemCount;

  return Status;
}

/* Draw the fastboot menu and start to detect the key's status */
VOID DisplayFastbootMenu (VOID)
{
  EFI_STATUS Status;
  OPTION_MENU_INFO *OptionMenuInfo;

  if (IsEnableDisplayMenuFlagSupported ()) {
    OptionMenuInfo = &gMenuInfo;
    DrawMenuInit ();
    OptionMenuInfo->LastMenuType = OptionMenuInfo->Info.MenuType;

    Status = FastbootMenuShowScreen (OptionMenuInfo);
    if (Status != EFI_SUCCESS) {
      DEBUG ((EFI_D_ERROR, "Unable to show fastboot menu on screen: %r\n",
              Status));
      return;
    }

    MenuKeysDetectionInit (OptionMenuInfo);
    DEBUG ((EFI_D_VERBOSE, "Creating fastboot menu keys detect event\n"));
  } else {
    DEBUG ((EFI_D_INFO, "Display menu is not enabled!\n"));
  }
}
