#include "qr_limited_view.h"
#include "libs/qrcode/lv_qrcode.h"

QRLimitedView::QRLimitedView(lv_obj_t* parent) : parent_(parent), qr_(nullptr) {}

QRLimitedView::~QRLimitedView() {
    if (qr_) {
        lv_obj_del(qr_);
        qr_ = nullptr;
    }
}

bool QRLimitedView::Show(const std::string& data) {
    const auto len = data.length();
    const auto ver = getVersion(len);
    // 超过V2直接不显示
    if (ver == QRVersion::NONE) {
        return false;
    }
    const auto size_px = (ver == QRVersion::V1) ? V1_SIZE : V2_SIZE;

    if (!qr_) {
        qr_ = lv_qrcode_create(parent_);
        lv_qrcode_set_dark_color(qr_, lv_color_black());
        lv_qrcode_set_light_color(qr_, lv_color_white());
    }
    lv_qrcode_set_size(qr_, size_px);
    lv_qrcode_update(qr_, data.c_str(), len);
    return true;
}

lv_obj_t* QRLimitedView::raw() const { return qr_; }

QRLimitedView::QRVersion QRLimitedView::getVersion(int len) {
    static constexpr int V1_MAX_LEN = 17;
    static constexpr int V2_MAX_LEN = 32;

    if (len <= V1_MAX_LEN)
        return QRVersion::V1;
    if (len <= V2_MAX_LEN)
        return QRVersion::V2;
    return QRVersion::NONE;
}