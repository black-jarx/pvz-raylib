#include "menubar.hpp"
#include "mods.hpp"

#include <string>

namespace menubar {

const std::vector<std::string> cardNameList = {
    c::CARD_SUNFLOWER, c::CARD_PEASHOOTER, c::CARD_SNOWPEASHOOTER, c::CARD_WALLNUT,
    c::CARD_CHERRYBOMB, c::CARD_THREEPEASHOOTER, c::CARD_REPEATERPEA, c::CARD_CHOMPER,
    c::CARD_PUFFSHROOM, c::CARD_POTATOMINE, c::CARD_SQUASH, c::CARD_SPIKEWEED,
    c::CARD_JALAPENO, c::CARD_SCAREDYSHROOM, c::CARD_SUNSHROOM, c::CARD_ICESHROOM,
    c::CARD_HYPNOSHROOM, c::CARD_WALLNUT, c::CARD_REDWALLNUT, c::CARD_LASERMINE
};

const std::vector<std::string> plantNameList = {
    c::SUNFLOWER, c::PEASHOOTER, c::SNOWPEASHOOTER, c::WALLNUT,
    c::CHERRYBOMB, c::THREEPEASHOOTER, c::REPEATERPEA, c::CHOMPER,
    c::PUFFSHROOM, c::POTATOMINE, c::SQUASH, c::SPIKEWEED,
    c::JALAPENO, c::SCAREDYSHROOM, c::SUNSHROOM, c::ICESHROOM,
    c::HYPNOSHROOM, c::WALLNUTBOWLING, c::REDWALLNUTBOWLING, c::LASERMINE
};

const std::vector<int> plantSunList = {
    50, 100, 175, 50, 150, 325, 200, 150, 0, 25, 50, 100, 125, 25, 25, 75, 75, 0, 0, 75
};

const std::vector<double> plantFrozenTimeList = {
    7500, 7500, 7500, 30000, 50000, 7500, 7500, 7500, 7500, 30000,
    30000, 7500, 50000, 7500, 7500, 50000, 30000, 0, 0, 10000
};

const std::vector<int> allCardList = {
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 19
};

void drawSunValue(int sunValue, int x, int y) {
    const int width = 32;
    const int height = 17;
    DrawRectangle(x, y, width, height, c::LIGHTYELLOW_COL);
    std::string text = std::to_string(sunValue);
    int fontSize = 16;
    int tw = MeasureText(text.c_str(), fontSize);
    int tx = x + width - tw - 1;
    DrawText(text.c_str(), tx, y + 1, fontSize, c::NAVYBLUE_COL);
}

std::vector<int> getCardPool(const mini_json::Value& data) {
    std::vector<int> pool;
    if (!data.isArray()) return pool;
    for (const auto& card : data.arrVal) {
        std::string tmp = card.at("name").asString();
        for (size_t i = 0; i < plantNameList.size(); ++i) {
            if (plantNameList[i] == tmp) {
                pool.push_back(static_cast<int>(i));
                break;
            }
        }
    }
    return pool;
}

// ==================== Card ====================
Card::Card(int x, int y, int idx, double scale)
    : nameIndex(idx),
      sunCost(plantSunList[static_cast<size_t>(idx)]),
      frozenTime(plantFrozenTimeList[static_cast<size_t>(idx)]),
      frozenTimer(-frozenTime),
      cachedTimeSinceFrozen_(frozenTime),
      cachedSunValue_(9999) {
    if (plantNameList[static_cast<size_t>(idx)] == c::LASERMINE) {
        rect.x = x;
        rect.y = y;
        rect.w = static_cast<int>(64 * scale);
        rect.h = static_cast<int>(90 * scale);
    } else {
        origImage_ = tool::ResourceManager::instance().getFullSingle(
            cardNameList[static_cast<size_t>(idx)], c::BLACK_COL, scale);
        rect.x = x;
        rect.y = y;
        rect.w = origImage_.w;
        rect.h = origImage_.h;
    }
}

bool Card::checkMouseClick(int mx, int my) const {
    return rect.contains(mx, my);
}

bool Card::canClick(int sunValue, double currentTime) const {
    if (mods::state().noCooldown) return sunCost <= sunValue;
    return sunCost <= sunValue && (currentTime - frozenTimer) > frozenTime;
}

void Card::setSelect(bool canSelect) {
    select_ = canSelect;
    baseAlpha_ = canSelect ? 255 : 128;
}

void Card::setFrozenTime(double currentTime) {
    frozenTimer = currentTime;
}

void Card::update(int sunValue, double currentTime) {
    if ((currentTime - refreshTimer_) >= 250.0) {
        cachedTimeSinceFrozen_ = currentTime - frozenTimer;
        cachedSunValue_ = sunValue;
        refreshTimer_ = currentTime;
    }
}

static void drawLaserMineCardArt(const tool::IntRect& r, unsigned char alpha) {
    Color bg{ 24, 34, 52, alpha };
    Color border{ 0, 220, 255, alpha };
    Color inner{ 40, 56, 84, alpha };
    Color crystal{ 0, 255, 230, alpha };
    Color core{ 255, 65, 90, alpha };
    Color footer{ 234, 233, 171, alpha };
    Color textCol{ 20, 24, 40, alpha };

    DrawRectangle(r.x, r.y, r.w, r.h, border);
    DrawRectangle(r.x + 2, r.y + 2, r.w - 4, r.h - 4, bg);
    DrawRectangle(r.x + 4, r.y + 4, r.w - 8, r.h - 22, inner);

    int cx = r.x + r.w / 2;
    int cy = r.y + (r.h - 20) / 2 + 2;
    // Steel base
    DrawRectangle(cx - 12, cy + 8, 24, 8, Color{ 95, 110, 130, alpha });
    // Crystal emitter
    DrawRectangle(cx - 9, cy - 8, 18, 16, crystal);
    DrawRectangle(cx - 5, cy - 4, 10, 8, core);
    // Laser ray icon
    DrawRectangle(cx + 9, cy - 2, r.right() - (cx + 12), 4, core);
    DrawRectangle(cx + 9, cy - 1, r.right() - (cx + 12), 2, Color{ 255, 255, 255, alpha });

    // Cost footer
    DrawRectangle(r.x + 4, r.bottom() - 18, r.w - 8, 14, footer);
    DrawText("75", r.x + r.w / 2 - 8, r.bottom() - 16, 12, textCol);
}

void Card::draw() const {
    bool isLaser = (nameIndex < static_cast<int>(plantNameList.size()) &&
                    plantNameList[static_cast<size_t>(nameIndex)] == c::LASERMINE);
    bool isCooling = (!mods::state().noCooldown && frozenTime > 0.0 && cachedTimeSinceFrozen_ < frozenTime);

    if (isLaser) {
        unsigned char a = baseAlpha_;
        if (sunCost > cachedSunValue_) a = 192;
        if (isCooling) a = 140;
        drawLaserMineCardArt(rect, a);
        if (isCooling) {
            int frozenHeight = static_cast<int>(((frozenTime - cachedTimeSinceFrozen_) / frozenTime) * rect.h);
            if (frozenHeight < 0) frozenHeight = 0;
            if (frozenHeight > rect.h) frozenHeight = rect.h;
            DrawRectangle(rect.x, rect.y, rect.w, frozenHeight, Color{ 0, 0, 0, 110 });
        }
        return;
    }

    if (!origImage_.valid()) return;
    if (isCooling) {
        int frozenHeight = static_cast<int>(((frozenTime - cachedTimeSinceFrozen_) / frozenTime) * rect.h);
        if (frozenHeight < 0) frozenHeight = 0;
        if (frozenHeight > rect.h) frozenHeight = rect.h;
        origImage_.drawCroppedY(rect.x, rect.y, 0, frozenHeight, 128);
        origImage_.drawCroppedY(rect.x, rect.y + frozenHeight, frozenHeight, rect.h - frozenHeight, 255);
    } else if (sunCost > cachedSunValue_) {
        origImage_.draw(rect.x, rect.y, 192);
    } else {
        origImage_.draw(rect.x, rect.y, baseAlpha_);
    }
}

// ==================== MoveCard ====================
MoveCard::MoveCard(int x, int y, const std::string& cName, const std::string& pName, double scale)
    : cardName(cName), plantName(pName) {
    origImage_ = tool::ResourceManager::instance().getFullSingle(cName, c::BLACK_COL, scale);
    origRect_ = { 0, 0, origImage_.w, origImage_.h };
    rect.x = x;
    rect.y = y;
    rect.w = 1;
    rect.h = origImage_.h;
}

bool MoveCard::checkMouseClick(int mx, int my) const {
    return rect.contains(mx, my);
}

void MoveCard::update(int leftX, double currentTime) {
    if (moveTimer_ == 0.0) {
        moveTimer_ = currentTime;
    } else if ((currentTime - moveTimer_) >= c::CARD_MOVE_TIME) {
        if (rect.x > leftX) {
            rect.x -= 1;
            if (rect.w < origRect_.w) {
                rect.w += 1;
            }
        }
        moveTimer_ += c::CARD_MOVE_TIME;
    }
}

void MoveCard::draw() const {
    origImage_.drawCroppedWidth(rect.x, rect.y, rect.w, 255);
}

// ==================== MenuBar ====================
MenuBar::MenuBar(const std::vector<int>& cardList, int sunValue)
    : sunValue_(sunValue) {
    image_ = tool::ResourceManager::instance().getFullSingle(c::MENUBAR_BACKGROUND, c::WHITE_COL, 1.0);
    rect_ = { 10, 0, image_.w, image_.h };
    int x = cardOffsetX_;
    int y = 8;
    for (int idx : cardList) {
        x += 55;
        cardList_.emplace_back(x, y, idx, 0.78);
    }
}

void MenuBar::update(double currentTime) {
    currentTime_ = currentTime;
    for (auto& card : cardList_) {
        card.update(sunValue_, currentTime_);
    }
}

std::optional<std::pair<std::string, int>> MenuBar::checkCardClick(int mx, int my) {
    for (size_t i = 0; i < cardList_.size(); ++i) {
        if (cardList_[i].checkMouseClick(mx, my)) {
            if (cardList_[i].canClick(sunValue_, currentTime_)) {
                return std::make_pair(plantNameList[static_cast<size_t>(cardList_[i].nameIndex)], static_cast<int>(i));
            }
            break;
        }
    }
    return std::nullopt;
}

bool MenuBar::checkMenuBarClick(int mx, int my) const {
    return rect_.contains(mx, my);
}

void MenuBar::setCardFrozenTime(const std::string& plantName) {
    for (auto& card : cardList_) {
        if (plantNameList[static_cast<size_t>(card.nameIndex)] == plantName) {
            card.setFrozenTime(currentTime_);
            break;
        }
    }
}

int MenuBar::cardSunCost(int index) const {
    if (index < 0 || index >= static_cast<int>(cardList_.size())) return 0;
    return cardList_[static_cast<size_t>(index)].sunCost;
}

void MenuBar::draw() const {
    image_.draw(rect_.x, rect_.y);
    drawSunValue(sunValue_, rect_.x + 21, rect_.bottom() - 21);
    for (const auto& card : cardList_) {
        card.draw();
    }
}

// ==================== MoveBar ====================
MoveBar::MoveBar(const std::vector<int>& cardPool)
    : cardPool_(cardPool), createTimer_(-c::MOVEBAR_CARD_FRESH_TIME) {
    image_ = tool::ResourceManager::instance().getFullSingle(c::MOVEBAR_BACKGROUND, c::WHITE_COL, 1.0);
    rect_ = { 90, 0, image_.w, image_.h };
    cardStartX_ = rect_.x + 8;
    cardEndX_ = rect_.right() - 5;
}

bool MoveBar::createCard() {
    if (!cardList_.empty() && cardList_.back().rect.right() > cardEndX_) {
        return false;
    }
    if (cardPool_.empty()) return false;
    int x = cardEndX_;
    int y = 6;
    int randIdx = GetRandomValue(0, static_cast<int>(cardPool_.size()) - 1);
    int cardIdx = cardPool_[static_cast<size_t>(randIdx)];
    std::string cName = cardNameList[static_cast<size_t>(cardIdx)] + "_move";
    std::string pName = plantNameList[static_cast<size_t>(cardIdx)];
    cardList_.emplace_back(x, y, cName, pName, 0.78);
    return true;
}

void MoveBar::update(double currentTime) {
    currentTime_ = currentTime;
    int leftX = cardStartX_;
    for (auto& card : cardList_) {
        card.update(leftX, currentTime_);
        leftX = card.rect.right() + 1;
    }
    if ((currentTime_ - createTimer_) > c::MOVEBAR_CARD_FRESH_TIME) {
        if (createCard()) {
            createTimer_ = currentTime_;
        }
    }
}

std::optional<std::pair<std::string, int>> MoveBar::checkCardClick(int mx, int my) {
    for (size_t i = 0; i < cardList_.size(); ++i) {
        if (cardList_[i].checkMouseClick(mx, my)) {
            return std::make_pair(cardList_[i].plantName, static_cast<int>(i));
        }
    }
    return std::nullopt;
}

bool MoveBar::checkMenuBarClick(int mx, int my) const {
    return rect_.contains(mx, my);
}

void MoveBar::deleteMoveCard(int index) {
    if (index >= 0 && index < static_cast<int>(cardList_.size())) {
        cardList_.erase(cardList_.begin() + index);
    }
}

void MoveBar::draw() const {
    image_.draw(rect_.x, rect_.y);
    for (const auto& card : cardList_) {
        card.draw();
    }
}

// ==================== Panel ====================
Panel::Panel(const std::vector<int>& cardList, int sunValue)
    : sunValue_(sunValue) {
    auto& rm = tool::ResourceManager::instance();
    menuImage_ = rm.getFullSingle(c::MENUBAR_BACKGROUND, c::WHITE_COL, 1.0);
    menuRect_ = { 0, 0, menuImage_.w, menuImage_.h };

    panelImage_ = rm.getFullSingle(c::PANEL_BACKGROUND, c::WHITE_COL, 1.0);
    panelRect_ = { 0, PANEL_Y_START, panelImage_.w, panelImage_.h };

    buttonImage_ = rm.getFullSingle(c::START_BUTTON, c::WHITE_COL, 1.0);
    buttonRect_ = { 155, 547, buttonImage_.w, buttonImage_.h };

    int x = PANEL_X_START - PANEL_X_INTERNAL;
    int y = PANEL_Y_START + 43 - PANEL_Y_INTERNAL;
    for (size_t i = 0; i < cardList.size(); ++i) {
        if (i % 8 == 0) {
            x = PANEL_X_START - PANEL_X_INTERNAL;
            y += PANEL_Y_INTERNAL;
        }
        x += PANEL_X_INTERNAL;
        cardList_.emplace_back(x, y, cardList[i], 0.75);
    }
}

void Panel::checkCardClick(int mx, int my) {
    int deleteIdx = -1;
    for (size_t i = 0; i < selectedCards_.size(); ++i) {
        if (deleteIdx >= 0) {
            selectedCards_[i].rect.x -= 55;
        } else if (selectedCards_[i].checkMouseClick(mx, my)) {
            deleteCard(selectedCards_[i].nameIndex);
            deleteIdx = static_cast<int>(i);
        }
    }
    if (deleteIdx >= 0) {
        selectedCards_.erase(selectedCards_.begin() + deleteIdx);
        --selectedNum_;
    }

    if (selectedNum_ == CARD_LIST_NUM) return;

    for (auto& card : cardList_) {
        if (card.checkMouseClick(mx, my)) {
            if (card.canSelect()) {
                addCard(card);
            }
            break;
        }
    }
}

void Panel::addCard(Card& card) {
    card.setSelect(false);
    int y = 8;
    int x = 78 + selectedNum_ * 55;
    selectedCards_.emplace_back(x, y, card.nameIndex, 0.78);
    ++selectedNum_;
}

void Panel::deleteCard(int index) {
    for (auto& card : cardList_) {
        if (card.nameIndex == index) {
            card.setSelect(true);
            break;
        }
    }
}

bool Panel::checkStartButtonClick(int mx, int my) const {
    if (selectedNum_ < CARD_LIST_NUM) return false;
    return buttonRect_.contains(mx, my);
}

std::vector<int> Panel::getSelectedCards() const {
    std::vector<int> out;
    out.reserve(selectedCards_.size());
    for (const auto& card : selectedCards_) {
        out.push_back(card.nameIndex);
    }
    return out;
}

void Panel::draw() const {
    menuImage_.draw(menuRect_.x, menuRect_.y);
    drawSunValue(sunValue_, 21, menuRect_.bottom() - 21);
    panelImage_.draw(panelRect_.x, panelRect_.y);
    for (const auto& card : cardList_) {
        card.draw();
    }
    for (const auto& card : selectedCards_) {
        card.draw();
    }
    if (selectedNum_ == CARD_LIST_NUM) {
        buttonImage_.draw(buttonRect_.x, buttonRect_.y);
    }
}

} // namespace menubar
