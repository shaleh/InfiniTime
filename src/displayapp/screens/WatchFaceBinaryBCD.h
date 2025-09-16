#pragma once

#include <components/alarm/AlarmController.h>
#include <lvgl/src/lv_core/lv_obj.h>
#include <chrono>
#include <cstdint>
#include "displayapp/screens/Screen.h"
#include "components/datetime/DateTimeController.h"
#include "components/ble/BleController.h"
#include "displayapp/widgets/StatusIcons.h"
#include "utility/DirtyValue.h"

namespace Pinetime {
  namespace Controllers {
    class Settings;
    class Battery;
    class Ble;
    class AlarmController;
    class NotificationManager;
    class HeartRateController;
    class MotionController;
  }

  namespace Applications {
    namespace Screens {

      class WatchFaceBinaryBCD : public Screen {
      public:
        WatchFaceBinaryBCD(Controllers::DateTime& dateTimeController,
                           const Controllers::Battery& batteryController,
                           const Controllers::Ble& bleController,
                           const Controllers::AlarmController& alarmController,
                           Controllers::NotificationManager& notificationManager,
                           Controllers::Settings& settingsController,
                           Controllers::HeartRateController& heartRateController,
                           Controllers::MotionController& motionController,
                           bool show_seconds);
        ~WatchFaceBinaryBCD() override;

        void Refresh() override;

      private:
        bool doShowSeconds = false;

        Utility::DirtyValue<std::chrono::time_point<std::chrono::system_clock, std::chrono::seconds>> currentDateTime;
        Utility::DirtyValue<uint8_t> displayedHours;
        Utility::DirtyValue<uint8_t> displayedMinutes;
        Utility::DirtyValue<uint32_t> stepCount;
        Utility::DirtyValue<uint8_t> heartbeat;
        Utility::DirtyValue<bool> heartbeatRunning;
        Utility::DirtyValue<bool> notificationState;
        using days = std::chrono::duration<int32_t, std::ratio<86400>>; // TODO: days is standard in c++20
        Utility::DirtyValue<std::chrono::time_point<std::chrono::system_clock, days>> currentDate;

        lv_obj_t* heartbeatIcon;
        lv_obj_t* heartbeatValue;
        lv_obj_t* stepIcon;
        lv_obj_t* stepValue;
        lv_obj_t* notificationIcon;

        static constexpr auto HOURS_BITS = 6;
        static constexpr auto MINUTES_BITS = 7;
        static constexpr auto SECONDS_BITS = 7;

        lv_obj_t* lableDate;
        lv_obj_t* labelAM;
        lv_obj_t* labelPM;
        lv_obj_t* hourPoints[HOURS_BITS];
        lv_obj_t* minutePoints[MINUTES_BITS];
        lv_obj_t* secondPoints[SECONDS_BITS];

        Controllers::DateTime& dateTimeController;
        Controllers::NotificationManager& notificationManager;
        Controllers::Settings& settingsController;
        Controllers::HeartRateController& heartRateController;
        Controllers::MotionController& motionController;

        lv_task_t* taskRefresh;
        Widgets::StatusIcons statusIcons;
      };
    }

    template <>
    struct WatchFaceTraits<WatchFace::BinaryBCD> {
      static constexpr WatchFace watchFace = WatchFace::BinaryBCD;
      static constexpr const char* name = "Binary BCD";

      static Screens::Screen* Create(AppControllers& controllers) {
        return new Screens::WatchFaceBinaryBCD(controllers.dateTimeController,
                                               controllers.batteryController,
                                               controllers.bleController,
                                               controllers.alarmController,
                                               controllers.notificationManager,
                                               controllers.settingsController,
                                               controllers.heartRateController,
                                               controllers.motionController,
                                               false);
      };

      static bool IsAvailable(Pinetime::Controllers::FS& /*filesystem*/) {
        return true;
      }
    };

    template <>
    struct WatchFaceTraits<WatchFace::BinaryBCDWithSeconds> {
      static constexpr WatchFace watchFace = WatchFace::BinaryBCDWithSeconds;
      static constexpr const char* name = "Binary BCD(s)";

      static Screens::Screen* Create(AppControllers& controllers) {
        return new Screens::WatchFaceBinaryBCD(controllers.dateTimeController,
                                               controllers.batteryController,
                                               controllers.bleController,
                                               controllers.alarmController,
                                               controllers.notificationManager,
                                               controllers.settingsController,
                                               controllers.heartRateController,
                                               controllers.motionController,
                                               true);
      };

      static bool IsAvailable(Pinetime::Controllers::FS& /*filesystem*/) {
        return true;
      }
    };
  }
}
