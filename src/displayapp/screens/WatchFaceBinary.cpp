#include "displayapp/screens/WatchFaceBinary.h"

#include <lvgl/lvgl.h>
#include <cstdio>
#include <cmath>
#include "displayapp/InfiniTimeTheme.h"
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

WatchFaceBinary::WatchFaceBinary(Controllers::DateTime& dateTimeController,
                                 const Controllers::Battery& batteryController,
                                 const Controllers::Ble& bleController,
                                 Controllers::NotificationManager& notificationManager,
                                 Controllers::Settings& settingsController,
                                 Controllers::HeartRateController& heartRateController,
                                 Controllers::MotionController& motionController,
                                 bool show_seconds)
  : doShowSeconds(show_seconds),
    dateTimeController {dateTimeController},
    notificationManager {notificationManager},
    settingsController {settingsController},
    heartRateController {heartRateController},
    motionController {motionController},
    statusIcons(batteryController, bleController)
{

  statusIcons.Create();

  notificationIcon = lv_label_create(lv_scr_act(), nullptr);
  lv_obj_set_style_local_text_color(notificationIcon, LV_LABEL_PART_MAIN, LV_STATE_DEFAULT, Colors::green);
  lv_label_set_text_static(notificationIcon, NotificationIcon::GetIcon(false));
  lv_obj_align(notificationIcon, nullptr, LV_ALIGN_IN_TOP_LEFT, 0, 0);

  lableDate = lv_label_create(lv_scr_act(), nullptr);
  lv_obj_align(lableDate, lv_scr_act(), LV_ALIGN_CENTER, 0, 78);
  lv_obj_set_style_local_text_color(lableDate, LV_LABEL_PART_MAIN, LV_STATE_DEFAULT, Colors::deepOrange);

  constexpr lv_coord_t pointSize = 32;
  constexpr lv_coord_t widthSpacer = 8;
  const auto offsetX = (lv_coord_t) ((LV_HOR_RES - ((pointSize * 6) + 2 * widthSpacer)) / 5);

  constexpr lv_coord_t hourY = 52;
  auto sizeRatio = 1.5;
  if (doShowSeconds) {
    sizeRatio = 1.25;
  }
  const auto offsetY = (lv_coord_t) (pointSize * sizeRatio);

  const lv_coord_t minuteY = hourY + offsetY;

  constexpr lv_coord_t tflOffsetX = 4;
  constexpr lv_coord_t tflHeight = (pointSize - tflOffsetX) / 2;
  constexpr lv_coord_t tflOffsetY = -4;

  auto labelAMpmX = (lv_coord_t) (widthSpacer + tflOffsetX + ((pointSize + offsetX) * 5));
  const lv_coord_t labelAMy = hourY + tflOffsetY;

  for (auto i = 0; i < HOURS_BITS; i++) {
    hourPoints[i] = lv_obj_create(lv_scr_act(), nullptr);
    lv_obj_set_style_local_bg_color(hourPoints[i], LV_BTN_PART_MAIN, LV_STATE_DEFAULT, BINARY_OFF_COLOR);
    lv_obj_set_style_local_radius(hourPoints[i], LV_BTN_PART_MAIN, LV_STATE_DEFAULT, LV_RADIUS_CIRCLE);
    lv_obj_set_size(hourPoints[i], pointSize, pointSize);
    lv_obj_set_pos(hourPoints[i], (lv_coord_t) (widthSpacer + ((pointSize + offsetX) * i)), hourY);
  }
  for (auto i = 0; i < MINUTES_BITS; i++) {
    minutePoints[i] = lv_obj_create(lv_scr_act(), nullptr);
    lv_obj_set_style_local_bg_color(minutePoints[i], LV_BTN_PART_MAIN, LV_STATE_DEFAULT, BINARY_OFF_COLOR);
    lv_obj_set_style_local_radius(minutePoints[i], LV_BTN_PART_MAIN, LV_STATE_DEFAULT, LV_RADIUS_CIRCLE);
    lv_obj_set_size(minutePoints[i], pointSize, pointSize);
    lv_obj_set_pos(minutePoints[i], (lv_coord_t) (widthSpacer + ((pointSize + offsetX) * i)), minuteY);

    if (doShowSeconds) {
      const lv_coord_t secondY = minuteY + offsetY;

      secondPoints[i] = lv_obj_create(lv_scr_act(), nullptr);
      lv_obj_set_style_local_bg_color(secondPoints[i], LV_BTN_PART_MAIN, LV_STATE_DEFAULT, BINARY_OFF_COLOR);
      lv_obj_set_style_local_radius(secondPoints[i], LV_BTN_PART_MAIN, LV_STATE_DEFAULT, LV_RADIUS_CIRCLE);
      lv_obj_set_size(secondPoints[i], pointSize, pointSize);
      lv_obj_set_pos(secondPoints[i], (lv_coord_t) (widthSpacer + ((pointSize + offsetX) * i)), secondY);
    }
  }

  labelAM = lv_label_create(lv_scr_act(), nullptr);
  lv_label_set_text_static(labelAM, "AM");
  lv_obj_set_pos(labelAM, labelAMpmX, labelAMy);
  lv_obj_set_style_local_text_color(labelAM, LV_LABEL_PART_MAIN, LV_STATE_DEFAULT, BINARY_OFF_COLOR);
  lv_obj_set_size(labelAM, pointSize, tflHeight);

  labelPM = lv_label_create(lv_scr_act(), nullptr);
  lv_label_set_text_static(labelPM, "PM");
  lv_obj_set_pos(labelPM, labelAMpmX, labelAMy + tflHeight + 1);
  lv_obj_set_style_local_text_color(labelPM, LV_LABEL_PART_MAIN, LV_STATE_DEFAULT, BINARY_OFF_COLOR);
  lv_obj_set_size(labelPM, pointSize, tflHeight);

  const auto is12HourModeSet = settingsController.GetClockType() == Controllers::Settings::ClockType::H12;
  lv_obj_set_hidden(hourPoints[HOURS_BITS - 1], is12HourModeSet);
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

WatchFaceBinary::~WatchFaceBinary() {
  lv_task_del(taskRefresh);
  lv_obj_clean(lv_scr_act());
}

void WatchFaceBinary::Refresh() {
  statusIcons.Update();

  notificationState = notificationManager.AreNewNotificationsAvailable();
  if (notificationState.IsUpdated()) {
    lv_label_set_text_static(notificationIcon, NotificationIcon::GetIcon(notificationState.Get()));
  }

  currentDateTime = std::chrono::time_point_cast<std::chrono::seconds>(dateTimeController.CurrentDateTime());

  if (currentDateTime.IsUpdated()) {
    auto hours = dateTimeController.Hours();

    const auto is12HourModeSet = settingsController.GetClockType() == Controllers::Settings::ClockType::H12;

    if (is12HourModeSet) {
      if (hours < 12) {
        lv_obj_set_style_local_text_color(labelAM, LV_LABEL_PART_MAIN, LV_STATE_DEFAULT, BINARY_ON_COLOR);
        lv_obj_set_style_local_text_color(labelPM, LV_LABEL_PART_MAIN, LV_STATE_DEFAULT, BINARY_OFF_COLOR);
      } else {
        if (hours != 12) {
          hours -= 12;
        }
        lv_obj_set_style_local_text_color(labelAM, LV_LABEL_PART_MAIN, LV_STATE_DEFAULT, BINARY_OFF_COLOR);
        lv_obj_set_style_local_text_color(labelPM, LV_LABEL_PART_MAIN, LV_STATE_DEFAULT, BINARY_ON_COLOR);
      }
    }

    lv_obj_set_hidden(hourPoints[HOURS_BITS - 1], is12HourModeSet);
    lv_obj_set_hidden(labelAM, !is12HourModeSet);
    lv_obj_set_hidden(labelPM, !is12HourModeSet);

    displayedHours = hours;
    if (displayedHours.IsUpdated()) {
      const auto bits = HOURS_BITS - (uint8_t) is12HourModeSet;

      for (auto i = 0; i < bits; i++) {
        lv_obj_set_style_local_bg_color(hourPoints[i], LV_BTN_PART_MAIN, LV_STATE_DEFAULT, (((hours >> i) & 0b1) != 0) ? BINARY_ON_COLOR : BINARY_OFF_COLOR);
      }
    }
 
    displayedMinutes = dateTimeController.Minutes();
    if (displayedMinutes.IsUpdated()) {
      const auto minutes = displayedMinutes.Get();
      for (auto i = 0; i < MINUTES_BITS; i++) {
        lv_obj_set_style_local_bg_color(minutePoints[i], LV_BTN_PART_MAIN, LV_STATE_DEFAULT, (((minutes >> i) & 0b1) != 0) ? BINARY_ON_COLOR : BINARY_OFF_COLOR);
      }
    }

    if (doShowSeconds) {
      const auto seconds = dateTimeController.Seconds();
      for (auto i = 0; i < SECONDS_BITS; i++) {
        lv_obj_set_style_local_bg_color(secondPoints[i], LV_BTN_PART_MAIN, LV_STATE_DEFAULT, (((seconds >> i) & 0b1) != 0) ? BINARY_ON_COLOR : BINARY_OFF_COLOR);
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
