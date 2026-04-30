#include "cube_wifi_board.h"
#include "esp_log.h"
#include "mcp_server.h"
#include "settings.h"

#define TAG "cube_wifi_board_tools"

namespace {
bool MoveHands(Servo& servo, int hand, int angle);
bool CalibrateHand(Servo& servo);
bool SelectOtaUrl(int selected);
}  // namespace

void CubeWifiBoard::InitializeTools() {
    auto& mcp_server = McpServer::GetInstance();

    mcp_server.AddTool("self-move_hand",
                       "机器人手部运动"
                       "hand_side: 表示左右手, 0:左手运动, 1:右手运动, 2:双手同时运动"
                       "angle: 运动角度, 平举是90度, 向上举起是180度",
                       PropertyList({Property("hand_side", kPropertyTypeInteger, 0, 2),
                                     Property("angle", kPropertyTypeInteger, 0, 180)}),
                       [this](const PropertyList& properties) -> ReturnValue {
                           auto hand = properties["hand_side"].value<int>();
                           auto angle = properties["angle"].value<int>();
                           return MoveHands(*servo_, hand, angle);
                       });

    mcp_server.AddTool(
        "self-calibrate_hand", "校正机器人的手臂", PropertyList(),
        [this](const PropertyList& properties) -> ReturnValue { return CalibrateHand(*servo_); });

    mcp_server.AddTool("self-select_ota_url",
                       "设置OTA地址\n"
                       "selected: 表示选择哪个地址\n"
                       "0:小智官方地址, 37:局域网37号服务器地址\n"
                       "81:局域网81号服务器地址, 181:局域网181号服务器地址\n"
                       "其他值:恢复默认地址",
                       PropertyList({Property("selected", kPropertyTypeInteger, 0, 200)}),
                       [this](const PropertyList& properties) -> ReturnValue {
                           auto selected = properties["selected"].value<int>();
                           return SelectOtaUrl(selected);
                       });
}

namespace {
bool MoveHands(Servo& servo, int hand, int angle) {
    ESP_LOGI(TAG, "move hand %d, angle %d", hand, angle);
    if (hand == 0) {
        servo.SetTarget(0, angle);
    } else if (hand == 1) {
        servo.SetTarget(1, angle);
    } else {
        servo.SetTarget(0, angle);
        servo.SetTarget(1, angle);
    }
    return true;
}

// TODO: 加入设置权限，例如校正时要始终按键
bool CalibrateHand(Servo& servo) {
    ESP_LOGI(TAG, "calibrate the position of hands");
    servo.CalibrateFlat(0);
    servo.CalibrateFlat(1);
    return true;
}

bool SelectOtaUrl(int selected) {
    static constexpr const char* url_37 = "http://192.168.255.37:8002/xiaozhi/ota/";
    static constexpr const char* url_81 = "http://172.16.255.81:8989/xiaozhi/ota/";
    static constexpr const char* url_181 = "http://172.16.255.181:8002/xiaozhi/ota/";
    static constexpr const char* url_xiaozhi = "https://api.tenclass.net/xiaozhi/ota/";

    const char* ota_url{};
    switch (selected) {
        case 0: {
            ota_url = url_xiaozhi;
            break;
        }
        case 37: {
            ota_url = url_37;
            break;
        }
        case 81: {
            ota_url = url_81;
            break;
        }
        case 181: {
            ota_url = url_181;
            break;
        }
        default: {
            ota_url = "";
            break;
        }
    }
    ESP_LOGI(TAG, "set ota_url: %s", ota_url);
    Settings settings("wifi", true);
    settings.SetString("ota_url", ota_url);
    return true;
}

}  // namespace
