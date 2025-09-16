#include "displayapp/screens/WatchFaceBinaryBCD.h"

#include <components/alarm/AlarmController.h>
#include <displayapp/InfiniTimeTheme.h>
#include <lvgl/lvgl.h>
#include <cstdio>
#include "displayapp/screens/ConfigWatchFacesBinary.h"
#include "displayapp/screens/NotificationIcon.h"
#include "displayapp/screens/Symbols.h"
#include "components/battery/BatteryController.h"
#include "components/ble/BleController.h"
#include "components/ble/NotificationManager.h"
#include "components/heartrate/HeartRateController.h"
#include "components/motion/MotionController.h"
#include "components/settings/Settings.h"

using namespace Pinetime::Applications::Screens;

WatchFaceBinaryBCD::WatchFaceBinaryBCD(Controllers::DateTime& dateTimeController,
                                       const Controllers::Battery& batteryController,
                                       const Controllers::Ble& bleController,
                                       const Controllers::AlarmController& alarmController,
                                       Controllers::NotificationManager& notificationManager,
                                       Controllers::Settings& settingsController,
                                       Controllers::HeartRateController& heartRateController,
                                       Controllers::MotionController& motionController,
                                       bool show_seconds)
  : doShowSeconds(show_seconds),
    hourPoints{},
    minutePoints{},
    secondPoints{},
    dateTimeController {dateTimeController},
    notificationManager {notificationManager},
    settingsController {settingsController},
    heartRateController {heartRateController},
    motionController {motionController},
    statusIcons(batteryController, bleController, alarmController)
 {
  statusIcons.Create();

  notificationIcon = lv_label_create(lv_scr_act(), nullptr);
  lv_obj_set_style_local_text_color(notificationIcon, LV_LABEL_PART_MAIN, LV_STATE_DEFAULT, BINARY_FACE_LABEL_COLOR);
  lv_label_set_text_static(notificationIcon, NotificationIcon::GetIcon(false));
  lv_obj_align(notificationIcon, nullptr, LV_ALIGN_IN_TOP_LEFT, 0, 0);

  lableDate = lv_label_create(lv_scr_act(), nullptr);
  lv_obj_align(lableDate, lv_scr_act(), LV_ALIGN_CENTER, 0, 70);
  lv_obj_set_style_local_text_color(lableDate, LV_LABEL_PART_MAIN, LV_STATE_DEFAULT, BINARY_FACE_DATE_LABEL_COLOR);

  constexpr lv_coord_t pointSize = 28;
  lv_coord_t widthSpacer;
  lv_coord_t innerSpacing;
  lv_coord_t outerSpacing;

  if (doShowSeconds) {
    widthSpacer = 8;
    innerSpacing = (lv_coord_t) ((LV_HOR_RES - (pointSize * (SECONDS_BITS - 1) + widthSpacer * 2)) / SECONDS_BITS);
    outerSpacing = (lv_coord_t) (innerSpacing * 2);
  } else {
    widthSpacer = pointSize + (pointSize / 2);
    innerSpacing = (lv_coord_t) ((LV_HOR_RES - (pointSize * (HOURS_BITS - 2) + widthSpacer * 2)) / HOURS_BITS);
    outerSpacing = (lv_coord_t) (innerSpacing * 4);
  }

  constexpr lv_coord_t offsetY = pointSize * 1.25;
  constexpr lv_coord_t bottomY = 32 + (offsetY * 3);

  for (auto i = 0; i < 4; i++) {
    const auto currentY = (lv_coord_t) (bottomY - (offsetY * i));
    // Hours
    // High
    if (2 > i) {
      hourPoints[i] = lv_obj_create(lv_scr_act(), nullptr);

      lv_obj_set_style_local_bg_color(hourPoints[i], LV_BTN_PART_MAIN, LV_STATE_DEFAULT, BINARY_FACE_OFF_COLOR);
      lv_obj_set_style_local_radius(hourPoints[i], LV_BTN_PART_MAIN, LV_STATE_DEFAULT, LV_RADIUS_CIRCLE);
      lv_obj_set_size(hourPoints[i], pointSize, pointSize);
      lv_obj_set_pos(hourPoints[i], widthSpacer, currentY);
    }
    // Low
    hourPoints[i + 2] = lv_obj_create(lv_scr_act(), nullptr);

    lv_obj_set_style_local_bg_color(hourPoints[i + 2], LV_BTN_PART_MAIN, LV_STATE_DEFAULT, BINARY_FACE_OFF_COLOR);
    lv_obj_set_style_local_radius(hourPoints[i + 2], LV_BTN_PART_MAIN, LV_STATE_DEFAULT, LV_RADIUS_CIRCLE);
    lv_obj_set_size(hourPoints[i + 2], pointSize, pointSize);
    lv_obj_set_pos(hourPoints[i + 2], (lv_coord_t) (widthSpacer + pointSize + innerSpacing), currentY);

    // Minutes
    // High
    if (3 > i) {
      minutePoints[i] = lv_obj_create(lv_scr_act(), nullptr);
      lv_obj_set_style_local_bg_color(minutePoints[i], LV_BTN_PART_MAIN, LV_STATE_DEFAULT, BINARY_FACE_OFF_COLOR);
      lv_obj_set_style_local_radius(minutePoints[i], LV_BTN_PART_MAIN, LV_STATE_DEFAULT, LV_RADIUS_CIRCLE);
      lv_obj_set_size(minutePoints[i], pointSize, pointSize);
      lv_obj_set_pos(minutePoints[i], (lv_coord_t) (widthSpacer + (pointSize * 2) + innerSpacing + outerSpacing), currentY);
    }
    // Low
    minutePoints[i + 3] = lv_obj_create(lv_scr_act(), nullptr);
    lv_obj_set_style_local_bg_color(minutePoints[i + 3], LV_BTN_PART_MAIN, LV_STATE_DEFAULT, BINARY_FACE_OFF_COLOR);
    lv_obj_set_style_local_radius(minutePoints[i + 3], LV_BTN_PART_MAIN, LV_STATE_DEFAULT, LV_RADIUS_CIRCLE);
    lv_obj_set_size(minutePoints[i + 3], pointSize, pointSize);
    lv_obj_set_pos(minutePoints[i + 3], (lv_coord_t) (widthSpacer + (pointSize * 3) + (innerSpacing * 2) + outerSpacing), currentY);

    if (doShowSeconds) {
      // High
      if (3 > i) {
        secondPoints[i] = lv_obj_create(lv_scr_act(), nullptr);
        lv_obj_set_style_local_bg_color(secondPoints[i], LV_BTN_PART_MAIN, LV_STATE_DEFAULT, BINARY_FACE_OFF_COLOR);
        lv_obj_set_style_local_radius(secondPoints[i], LV_BTN_PART_MAIN, LV_STATE_DEFAULT, LV_RADIUS_CIRCLE);
        lv_obj_set_size(secondPoints[i], pointSize, pointSize);
        lv_obj_set_pos(secondPoints[i], (lv_coord_t) (widthSpacer + (pointSize * 4) + (innerSpacing * 2) + (outerSpacing * 2)), currentY);
      }
      // Low
      secondPoints[i + 3] = lv_obj_create(lv_scr_act(), nullptr);
      lv_obj_set_style_local_bg_color(secondPoints[i + 3], LV_BTN_PART_MAIN, LV_STATE_DEFAULT, BINARY_FACE_OFF_COLOR);
      lv_obj_set_style_local_radius(secondPoints[i + 3], LV_BTN_PART_MAIN, LV_STATE_DEFAULT, LV_RADIUS_CIRCLE);
      lv_obj_set_size(secondPoints[i + 3], pointSize, pointSize);
      lv_obj_set_pos(secondPoints[i + 3], (lv_coord_t) (widthSpacer + (pointSize * 5) + (innerSpacing * 3) + (outerSpacing * 2)), currentY);
    }
  }

  constexpr lv_coord_t tflSpacing = 4;
  constexpr auto tflHeight = (lv_coord_t) ((pointSize / 2) - tflSpacing);

  const auto labelAMpmX = static_cast<lv_coord_t>(widthSpacer + 1);
  constexpr auto labelAMy = (lv_coord_t) (bottomY - offsetY - 4);

  labelAM = lv_label_create(lv_scr_act(), nullptr);
  lv_label_set_text_static(labelAM, "AM");
  lv_obj_set_pos(labelAM, labelAMpmX, labelAMy);
  lv_obj_set_style_local_text_color(labelAM, LV_LABEL_PART_MAIN, LV_STATE_DEFAULT, BINARY_FACE_OFF_COLOR);
  lv_obj_set_size(labelAM, pointSize, tflHeight);

  labelPM = lv_label_create(lv_scr_act(), nullptr);
  lv_label_set_text_static(labelPM, "PM");
  lv_obj_set_pos(labelPM, labelAMpmX, labelAMy + tflHeight + tflSpacing);
  lv_obj_set_style_local_text_color(labelPM, LV_LABEL_PART_MAIN, LV_STATE_DEFAULT, BINARY_FACE_OFF_COLOR);
  lv_obj_set_size(labelPM, pointSize, tflHeight);

  const auto is12HourModeSet = settingsController.GetClockType() == Controllers::Settings::ClockType::H12;
  lv_obj_set_hidden(hourPoints[1], is12HourModeSet);
  lv_obj_set_hidden(labelAM, !is12HourModeSet);
  lv_obj_set_hidden(labelPM, !is12HourModeSet);

  heartbeatIcon = lv_label_create(lv_scr_act(), nullptr);
  lv_label_set_text_static(heartbeatIcon, Symbols::heartBeat);
  lv_obj_set_style_local_text_color(heartbeatIcon, LV_LABEL_PART_MAIN, LV_STATE_DEFAULT, lv_color_hex(0xCE1B1B));
  lv_obj_align(heartbeatIcon, lv_scr_act(), LV_ALIGN_IN_BOTTOM_LEFT, 0, 0);

  heartbeatValue = lv_label_create(lv_scr_act(), nullptr);
  lv_obj_set_style_local_text_color(heartbeatValue, LV_LABEL_PART_MAIN, LV_STATE_DEFAULT, lv_color_hex(0xCE1B1B));
  lv_label_set_text_static(heartbeatValue, "");
  lv_obj_align(heartbeatValue, heartbeatIcon, LV_ALIGN_OUT_RIGHT_MID, 5, 0);

  stepValue = lv_label_create(lv_scr_act(), nullptr);
  lv_obj_set_style_local_text_color(stepValue, LV_LABEL_PART_MAIN, LV_STATE_DEFAULT, lv_color_hex(0x00FFE7));
  lv_label_set_text_static(stepValue, "0");
  lv_obj_align(stepValue, lv_scr_act(), LV_ALIGN_IN_BOTTOM_RIGHT, 0, 0);

  stepIcon = lv_label_create(lv_scr_act(), nullptr);
  lv_obj_set_style_local_text_color(stepIcon, LV_LABEL_PART_MAIN, LV_STATE_DEFAULT, lv_color_hex(0x00FFE7));
  lv_label_set_text_static(stepIcon, Symbols::shoe);
  lv_obj_align(stepIcon, stepValue, LV_ALIGN_OUT_LEFT_MID, -5, 0);

  taskRefresh = lv_task_create(RefreshTaskCallback, LV_DISP_DEF_REFR_PERIOD, LV_TASK_PRIO_MID, this);
  Refresh();
}

WatchFaceBinaryBCD::~WatchFaceBinaryBCD() {
  lv_task_del(taskRefresh);
  lv_obj_clean(lv_scr_act());
}

void WatchFaceBinaryBCD::Refresh() {
  statusIcons.Update();

  notificationState = notificationManager.AreNewNotificationsAvailable();
  if (notificationState.IsUpdated()) {
    lv_label_set_text_static(notificationIcon, NotificationIcon::GetIcon(notificationState.Get()));
  }

  currentDateTime = std::chrono::time_point_cast<std::chrono::seconds>(dateTimeController.CurrentDateTime());
  if (currentDateTime.IsUpdated()) {
    uint8_t hours = dateTimeController.Hours();
    const auto is12HourModeSet = settingsController.GetClockType() == Controllers::Settings::ClockType::H12;

    if (is12HourModeSet) {
      if (hours >= 12) {
        if (hours != 12) {
          hours -= 12;
        }
        lv_obj_set_style_local_text_color(labelAM, LV_LABEL_PART_MAIN, LV_STATE_DEFAULT, BINARY_FACE_OFF_COLOR);
        lv_obj_set_style_local_text_color(labelPM, LV_LABEL_PART_MAIN, LV_STATE_DEFAULT, BINARY_FACE_ON_COLOR);
      } else {
        if (0 == hours) {
          hours = 12;
        }
        lv_obj_set_style_local_text_color(labelAM, LV_LABEL_PART_MAIN, LV_STATE_DEFAULT, BINARY_FACE_ON_COLOR);
        lv_obj_set_style_local_text_color(labelPM, LV_LABEL_PART_MAIN, LV_STATE_DEFAULT, BINARY_FACE_OFF_COLOR);
      }
    }

    lv_obj_set_hidden(hourPoints[1], is12HourModeSet);
    lv_obj_set_hidden(labelAM, !is12HourModeSet);
    lv_obj_set_hidden(labelPM, !is12HourModeSet);

    displayedHours = hours;
    if (displayedHours.IsUpdated()) {
      const auto tens = hours / 10;
      const auto ones = hours % 10;

      // tens
      lv_obj_set_style_local_bg_color(hourPoints[0], LV_BTN_PART_MAIN, LV_STATE_DEFAULT, ((tens & 1) != 0) ? BINARY_FACE_ON_COLOR : BINARY_FACE_OFF_COLOR);
      lv_obj_set_style_local_bg_color(hourPoints[1], LV_BTN_PART_MAIN, LV_STATE_DEFAULT, (((tens >> 1) & 1) != 0) ? BINARY_FACE_ON_COLOR : BINARY_FACE_OFF_COLOR);
      // ones
      for (auto i = 2; i < HOURS_BITS; i++) {
        lv_obj_set_style_local_bg_color(hourPoints[i], LV_BTN_PART_MAIN, LV_STATE_DEFAULT, (((ones >> (i-2)) & 1) != 0) ? BINARY_FACE_ON_COLOR : BINARY_FACE_OFF_COLOR);
      }
    }

    const auto minutes = dateTimeController.Minutes();
    displayedMinutes = minutes;
    if (displayedMinutes.IsUpdated()) {
      const auto tens = minutes / 10;
      const auto ones = minutes % 10;
  
      for (auto i = 0; i < 3; i++) {
        lv_obj_set_style_local_bg_color(minutePoints[i], LV_BTN_PART_MAIN, LV_STATE_DEFAULT, (((tens >> i) & 1) != 0) ? BINARY_FACE_ON_COLOR : BINARY_FACE_OFF_COLOR);
      }
      for (auto i = 3; i < SECONDS_BITS; i++) {
        lv_obj_set_style_local_bg_color(minutePoints[i], LV_BTN_PART_MAIN, LV_STATE_DEFAULT, ((ones >> (i-3) & 1) != 0) ? BINARY_FACE_ON_COLOR : BINARY_FACE_OFF_COLOR);
      }
    }

    if (doShowSeconds) {
      const auto seconds = dateTimeController.Seconds();
      const auto tens = seconds / 10;
      const auto ones = seconds % 10;
      for (auto i = 0; i < 4; i++) {
        lv_obj_set_style_local_bg_color(secondPoints[i], LV_BTN_PART_MAIN, LV_STATE_DEFAULT, (((tens >> i) & 1) != 0) ? BINARY_FACE_ON_COLOR : BINARY_FACE_OFF_COLOR);
      }
      for (auto i = 0; i < 4; i++) {
        lv_obj_set_style_local_bg_color(secondPoints[i + 3], LV_BTN_PART_MAIN, LV_STATE_DEFAULT, (((ones >> i) & 1) != 0) ? BINARY_FACE_ON_COLOR : BINARY_FACE_OFF_COLOR);
      }
    }

    currentDate = std::chrono::time_point_cast<days>(currentDateTime.Get());
    if (currentDate.IsUpdated()) {
      const auto year = dateTimeController.Year();
      const auto day = dateTimeController.Day();
      if (is12HourModeSet) {
        lv_label_set_text_fmt(lableDate,
                              "%s %s %d %d",
                              dateTimeController.DayOfWeekShortToString(),
                              dateTimeController.MonthShortToString(),
                              day,
                              year);
      } else {
        lv_label_set_text_fmt(lableDate,
                              "%s %d %s %d",
                              dateTimeController.DayOfWeekShortToString(),
                              day,
                              dateTimeController.MonthShortToString(),
                              year);
      }
      lv_obj_realign(lableDate);
    }
  }

  heartbeat = heartRateController.HeartRate();
  heartbeatRunning = heartRateController.State() != Controllers::HeartRateController::States::Stopped;
  if (heartbeat.IsUpdated() || heartbeatRunning.IsUpdated()) {
    if (heartbeatRunning.Get()) {
      lv_obj_set_style_local_text_color(heartbeatIcon, LV_LABEL_PART_MAIN, LV_STATE_DEFAULT, lv_color_hex(0xCE1B1B));
      lv_label_set_text_fmt(heartbeatValue, "%d", heartbeat.Get());
    } else {
      lv_obj_set_style_local_text_color(heartbeatIcon, LV_LABEL_PART_MAIN, LV_STATE_DEFAULT, lv_color_hex(0x1B1B1B));
      lv_label_set_text_static(heartbeatValue, "");
    }

    lv_obj_realign(heartbeatIcon);
    lv_obj_realign(heartbeatValue);
  }

  stepCount = motionController.NbSteps();
  if (stepCount.IsUpdated()) {
    lv_label_set_text_fmt(stepValue, "%lu", stepCount.Get());
    lv_obj_realign(stepValue);
    lv_obj_realign(stepIcon);
  }
}
