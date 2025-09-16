#pragma once

#include <arduinoFFT/src/types.h>
#include <components/alarm/AlarmController.h>
#include <lvgl/src/lv_core/lv_obj.h>
#include <chrono>
#include <cstdint>
#include <memory>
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
    class DateTime;
    class NotificationManager;
    class HeartRateController;
    class MotionController;
  }

  namespace Applications {
    namespace Screens {

      class WatchFaceBinary : public Screen {
      public:
        WatchFaceBinary(Controllers::DateTime& dateTimeController,
                        const Controllers::Battery& batteryController,
                        const Controllers::Ble& bleController,
                         const Controllers::AlarmController& alarmController,
                        Controllers::NotificationManager& notificationManager,
                        Controllers::Settings& settingsController,
                        Controllers::HeartRateController& heartRateController,
                        Controllers::MotionController& motionController,
                        bool show_seconds);
        WatchFaceBinary& operator=(const WatchFaceBinary&) = delete;
        ~WatchFaceBinary() override;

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

        lv_obj_t* labelDate;
        lv_obj_t* labelAM;
        lv_obj_t* labelPM;

        static constexpr auto HOURS_BITS = 5;
        static constexpr auto MINUTES_BITS = 6;

        lv_obj_t* hourPoints[HOURS_BITS];
        lv_obj_t* minutePoints[MINUTES_BITS];
        lv_obj_t* secondPoints[MINUTES_BITS];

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
    struct WatchFaceTraits<WatchFace::Binary> {
      static constexpr WatchFace watchFace = WatchFace::Binary;
      static constexpr const char* name = "Binary";

      static Screens::Screen* Create(AppControllers& controllers) {
        return new Screens::WatchFaceBinary(controllers.dateTimeController,
                                            controllers.batteryController,
                                            controllers.bleController,
                                            controllers.alarmController,
                                            controllers.notificationManager,
                                            controllers.settingsController,
                                            controllers.heartRateController,
                                            controllers.motionController,
                                            false);
      }

      static bool IsAvailable(Pinetime::Controllers::FS& /*filesystem*/) {
        return true;
      }
    };

    template <>
    struct WatchFaceTraits<WatchFace::BinaryWithSeconds> {
      static constexpr WatchFace watchFace = WatchFace::BinaryWithSeconds;
      static constexpr const char* name = "Binary (s)";

      static Screens::Screen* Create(AppControllers& controllers) {
        return new Screens::WatchFaceBinary(controllers.dateTimeController,
                                            controllers.batteryController,
                                            controllers.bleController,
                                            controllers.alarmController,
                                            controllers.notificationManager,
                                            controllers.settingsController,
                                            controllers.heartRateController,
                                            controllers.motionController,
                                            true);
      }

      static bool IsAvailable(Pinetime::Controllers::FS& /*filesystem*/) {
        return true;
      }
    };
  }
}
