#pragma once

#include <string>
#include "lvgl.h"

class QRLimitedView {
public:
    explicit QRLimitedView(lv_obj_t* parent);
    ~QRLimitedView();
    bool Show(const std::string& data);
    lv_obj_t* raw() const;

private:
    lv_obj_t* parent_;
    lv_obj_t* qr_;
    enum class QRVersion { NONE, V1, V2 };
    static constexpr int V1_SIZE = 88;
    static constexpr int V2_SIZE = 80;
    QRVersion getVersion(int len);
};

/*
QRLimitedView qr(screen);

bool ok = qr.show("https://example.com");

if (!ok) {
    printf("QR too long, not supported (V1/V2 limit)\n");
}
*/
