#pragma once

#include "assets.h"
#include "lv_eaf.h"

namespace anim {
struct Emoji;

class EmojiPlayer {
private:
    static constexpr int kNumScreens_ = 2;
    lv_image_dsc_t animation_eaf_[kNumScreens_];

public:
    EmojiPlayer(lv_obj_t* screens[kNumScreens_]);
    ~EmojiPlayer();
    using FinishCallback = std::function<void()>;

    void SetFinishCallback(FinishCallback cb);

    int StartPlayer(const std::string& asset_name, bool repeat, int fps);
    void StopLoop();
    void StopPlayer();
    void PlayEmoji(const Emoji* e, bool repeat = true);
    const Emoji* FindEmoji(const char* name);
    bool Busy();

private:
    FinishCallback on_finish_ = nullptr;
    enum class Phase { FadeIn, Hold, FadeOut };
    struct State {
        const Emoji* emoji = nullptr;
        Phase phase = Phase::FadeIn;
        bool loop_forever = false;
    };
    lv_obj_t* anims_[kNumScreens_];
    State state_;

private:
    void PlayFile(const char* file, bool repeat = false);
    void OnAnimationFinished();
    static void OnAnimEvent(lv_event_t* e);
};

class AnimationScheduler {
public:
    AnimationScheduler(std::unique_ptr<anim::EmojiPlayer> player);
    int Play(const std::string& name, bool repeat = true);

private:
    struct Context {
        const struct Emoji* emoji_{nullptr};
        bool repeat{false};
    };

    std::unique_ptr<anim::EmojiPlayer> player_;
    Context prev_;
    Context current_;
    Context next_;
};

}  // namespace anim
