#include "emoji_player.h"
#include <cstring>
#include "esp_log.h"
#include "esp_random.h"

static const char* TAG = "emoji";

namespace anim {

// Emoji asset name mapping based on usage pattern
// TODO replace with const char*

EmojiPlayer::EmojiPlayer(lv_obj_t* screens[kNumScreens_]) {
    ESP_LOGI(TAG, "Create EmojiPlayer on %d screens", kNumScreens_);

    for (int i = 0; i < kNumScreens_; i++) {
        anims_[i] = lv_eaf_create(screens[i]);
        lv_obj_align(anims_[i], LV_ALIGN_CENTER, 0, 0);
        lv_obj_add_event_cb(anims_[i], OnAnimEvent, LV_EVENT_READY, this);
    }
}

EmojiPlayer::~EmojiPlayer() {
    for (int i = 0; i < kNumScreens_; i++) {
        if (anims_[i]) {
            lv_obj_del(anims_[i]);
        }
    }
}

void EmojiPlayer::StopPlayer() {
    for (auto& anim : anims_) {
        lv_eaf_pause(anim);
    }
}

struct Emoji {
    const char* name;
    const char* fade_in;
    const char* hold;
    const char* fade_out;
};

const Emoji kEmojis[] = {
    {"idle", "idle_in.eaf", "idle.eaf", "idle_out.eaf"},                          // 01_default_idle
    {"happy", "happy_in.eaf", "happy.eaf", "happy_out.eaf"},                      // 02_happy
    {"sad", "sad_in.eaf", "sad.eaf", "sad_out.eaf"},                              // 03_sad
    {"emo", "emo_in.eaf", "emo.eaf", "emo_out.eaf"},                              // 04_emo
    {"sleepy", "sleepy_in.eaf", "sleepy.eaf", "sleepy_out.eaf"},                  // 05_sleepy
    {"eyeroll", "eyeroll_in.eaf", "eyeroll.eaf", "eyeroll_out.eaf"},              // 06_eyeroll
    {"love", "love_in.eaf", "love.eaf", "love_out.eaf"},                          // 07_love
    {"starry", "starry_in.eaf", "starry.eaf", "starry_out.eaf"},                  // 08_starry
    {"shy", "shy_in.eaf", "shy.eaf", "shy_out.eaf"},                              // 09_shy
    {"dizzy", "dizzy_in.eaf", "dizzy.eaf", "dizzy_out.eaf"},                      // 10_dizzy
    {"angry", "angry_in.eaf", "angry.eaf", "angry_out.eaf"},                      // 11_angry
    {"surprised", "surprised_in.eaf", "surprised.eaf", "surprised_out.eaf"},      // 12_surprised
    {"zoning_out", "zoning_out_in.eaf", "zoning_out.eaf", "zoning_out_out.eaf"},  // 13_zoning_out
    {"charging", "charging_in.eaf", "charging.eaf", "charging_out.eaf"},          // 14_charging
    {"wink", "wink_in.eaf", "wink.eaf", "wink_out.eaf"},                          // 15_wink
    {"thinking", "thinking_in.eaf", "thinking.eaf", "thinking_out.eaf"},          // 16_thinking
    {"listening", "listening_in.eaf", "listening.eaf", "listening_out.eaf"},      // 17_listening
    {"speaking", "speaking_in.eaf", "speaking.eaf", "speaking_out.eaf"},          // 18_speaking
    {"low_battery", "low_battery_in.eaf", "low_battery.eaf",
     "low_battery_out.eaf"},                                                      // 19_low_battery
    {"no_network", "no_network_in.eaf", "no_network.eaf", "no_network_out.eaf"},  // 20_no_network
    {"loading", "loading_in.eaf", "loading.eaf", "loading_out.eaf"},              // 21_loading
    {"success", "success_in.eaf", "success.eaf", "success_out.eaf"},              // 22_success
    {"error", "error_in.eaf", "error.eaf", "error_out.eaf"},                      // 23_error
    {"recording", "recording_in.eaf", "recording.eaf", "recording_out.eaf"},      // 24_recording
    {"updating", "updating_in.eaf", "updating.eaf", "updating_out.eaf"},          // 25_updating
    {"about_to_cry", "about_to_cry_in.eaf", "about_to_cry.eaf",
     "about_to_cry_out.eaf"},                                                 // 26_about_to_cry
    {"smug", "smug_in.eaf", "smug.eaf", "smug_out.eaf"},                      // 27_smug
    {"disgusted", "disgusted_in.eaf", "disgusted.eaf", "disgusted_out.eaf"},  // 28_disgusted
    {"craving", "craving_in.eaf", "craving.eaf", "craving_out.eaf"},          // 29_craving
    {"touched", "touched_in.eaf", "touched.eaf", "touched_out.eaf"},          // 30_touched
    {"clingy", "clingy_in.eaf", "clingy.eaf", "clingy_out.eaf"},              // 31_clingy
    {"playful", "playful_in.eaf", "playful.eaf", "playful_out.eaf"},          // 32_playful
    {"bored", "bored_in.eaf", "bored.eaf", "bored_out.eaf"},                  // 33_bored
    {"confused", "confused_in.eaf", "confused.eaf", "confused_out.eaf"},      // 34_confused
    {"greeting", "greeting_in.eaf", "greeting.eaf", "greeting_out.eaf"},      // 35_greeting
};

#if 0
static const Emoji* kRandomPool[] = {&kEmojis[0], &kEmojis[1], &kEmojis[2], &kEmojis[0],
                                     &kEmojis[1], &kEmojis[0], &kEmojis[1], &kEmojis[0],
                                     &kEmojis[1], &kEmojis[0], &kEmojis[1], &kEmojis[3]};
#endif

void EmojiPlayer::PlayEmoji(const Emoji* e, bool repeat) {
    if (!e)
        return;

    state_.emoji = e;
    state_.loop_forever = repeat;

    state_.phase = Phase::FadeIn;
    PlayFile(e->fade_in);
}

void EmojiPlayer::PlayFile(const char* file, bool repeat) {
    if (!file)
        return;

    void* src_data = nullptr;
    size_t src_len = 0;

    auto& assets = Assets::GetInstance();
    if (!assets.GetAssetData(file, src_data, src_len)) {
        ESP_LOGE(TAG, "Failed to get asset data for %s", file);
        return;
    }

    ESP_LOGI(TAG, "Play: %s", file);
    for (int i = 0; i < kNumScreens_; i++) {
        memset(&animation_eaf_[i], 0, sizeof(lv_image_dsc_t));
        animation_eaf_[i].data = static_cast<const uint8_t*>(src_data);
        animation_eaf_[i].data_size = src_len;
        lv_eaf_set_src(anims_[i], &animation_eaf_[i]);

        if (lv_eaf_is_loaded(anims_[i])) {
            lv_eaf_set_frame_delay(anims_[i], 30);
            lv_eaf_set_loop_enabled(anims_[i], repeat);
            lv_eaf_pause(anims_[i]);

        } else {
            ESP_LOGW(TAG, "load failed!");
        }
    }

    for (auto& anim : anims_) {
        lv_eaf_resume(anim);
    }
}

void EmojiPlayer::OnAnimEvent(lv_event_t* e) {
    static uint8_t ready_mask = 0;
    if (lv_event_get_code(e) != LV_EVENT_READY)
        return;

    auto* player = static_cast<EmojiPlayer*>(lv_event_get_user_data(e));
    lv_obj_t* obj = static_cast<lv_obj_t*>(lv_event_get_target(e));

    if (obj == player->anims_[0]) {
        ready_mask |= 1;
    } else if (obj == player->anims_[1]) {
        ready_mask |= 2;
    }

    if (ready_mask == 3) {
        ready_mask = 0;
        lv_async_call([](void* p) { static_cast<EmojiPlayer*>(p)->OnAnimationFinished(); }, player);
    }
}

void EmojiPlayer::OnAnimationFinished() {
    bool finished = false;
    auto* e = state_.emoji;
    if (!e)
        return;

    switch (state_.phase) {
        case Phase::FadeIn:
            state_.phase = Phase::Hold;
            PlayFile(e->hold, state_.loop_forever);
            break;

        case Phase::Hold:
            state_.loop_forever = false;
            if (e->fade_out) {
                state_.phase = Phase::FadeOut;
                PlayFile(e->fade_out);
            } else {
                finished = true;
            }

            break;

        case Phase::FadeOut:
            finished = true;
            break;
    }

    if (finished && on_finish_) {
        on_finish_();
    }
}

const Emoji* EmojiPlayer::FindEmoji(const char* name) {
    for (auto& e : kEmojis) {
        if (strcmp(e.name, name) == 0) {
            return &e;
        }
    }
    return nullptr;
}

int EmojiPlayer::StartPlayer(const std::string& name, bool repeat, int fps) {
    int ret = 0;
    ESP_LOGI(TAG, "asset_name: %s", name.c_str());

    // StopPlayer();

    const Emoji* e = FindEmoji(name.c_str());
    if (e) {
        PlayEmoji(e, false);
    } else {
        ret = -1;
        ESP_LOGW(TAG, "Emoji not found: %s", name.c_str());
    }
    return ret;
}

bool EmojiPlayer::Busy() { return state_.phase == Phase::Hold; }

void EmojiPlayer::StopLoop() {
    if (state_.phase == Phase::Hold) {
        // ESP_LOGI(TAG, "stop loop");
        state_.loop_forever = false;
        for (int i = 0; i < kNumScreens_; i++) {
            lv_eaf_set_loop_enabled(anims_[i], false);
        }
    }
}

void EmojiPlayer::SetFinishCallback(FinishCallback cb) { on_finish_ = cb; }

// AnimationScheduler

AnimationScheduler::AnimationScheduler(std::unique_ptr<anim::EmojiPlayer> player) {
    player_ = std::move(player);
    player_->SetFinishCallback([this]() {
        if (next_.emoji_) {
            if (current_.repeat) {  // only store repeat emoji
                prev_ = current_;
            } else {
                prev_ = {};
            }
            current_ = next_;
            next_ = {};
        } else if (prev_.emoji_) {
            current_ = prev_;
            prev_ = {};
        } else {  // TODO: 临时添加，一次性动画结束后，如果没有待播放，播放默认
            current_ = {&kEmojis[0], true};
        }
        player_->PlayEmoji(current_.emoji_, current_.repeat);
    });
}

int AnimationScheduler::Play(const std::string& name, bool repeat) {
    int ret = -1;
    const struct Emoji* emoji = player_->FindEmoji(name.c_str());
    if (emoji == nullptr) {
        ESP_LOGW(TAG, "%s not found", name.c_str());
        return ret;
    }

    ret = 0;
    if (emoji != current_.emoji_) {
        Context emoji_ctx = {emoji, repeat};
        if (player_->Busy()) {
            player_->StopLoop();
            next_ = emoji_ctx;
        } else {
            player_->PlayEmoji(emoji, repeat);
            current_ = emoji_ctx;
            next_ = {};
        }
    }
    return ret;
}

}  // namespace anim
