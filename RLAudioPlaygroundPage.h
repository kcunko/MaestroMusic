#pragma once

#include "RLPage.h"

class RLAudioPlaygroundPage : public RLPage {
public:
    RLAudioPlaygroundPage(r::Rectangle position, std::function<void()> goBack);
    ~RLAudioPlaygroundPage() override;

    CMDPtr processCommands() override;

private:
    struct Content;
    std::unique_ptr<Content> content;
};
