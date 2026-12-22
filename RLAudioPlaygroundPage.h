#pragma once

#include "RLPage.h"

class RLAudioPlaygroundPage : public RLPage {
public:
    RLAudioPlaygroundPage(r::Rectangle position, std::function<void()> goBack);
    ~RLAudioPlaygroundPage() override;

    CMDPtr processCommands() override;

protected:
    bool processPageInput(const RLInputData& input) override;

private:
    struct Content;
    std::unique_ptr<Content> content;
};
