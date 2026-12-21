#pragma once

#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "constants.hpp"
#include "json_mini.hpp"
#include "tool.hpp"

namespace menubar {

constexpr int PANEL_Y_START = 87;
constexpr int PANEL_X_START = 22;
constexpr int PANEL_Y_INTERNAL = 74;
constexpr int PANEL_X_INTERNAL = 53;
constexpr int CARD_LIST_NUM = 8;

extern const std::vector<std::string> cardNameList;
extern const std::vector<std::string> plantNameList;
extern const std::vector<int> plantSunList;
extern const std::vector<double> plantFrozenTimeList;
extern const std::vector<int> allCardList;

void drawSunValue(int sunValue, int x, int y);
std::vector<int> getCardPool(const mini_json::Value& data);

class Card {
public:
    Card(int x, int y, int nameIndex, double scale = 0.78);

    bool checkMouseClick(int mx, int my) const;
    bool canClick(int sunValue, double currentTime) const;
    bool canSelect() const { return select_; }
    void setSelect(bool canSelect);
    void setFrozenTime(double currentTime);
    void update(int sunValue, double currentTime);
    void draw() const;

    tool::IntRect rect{};
    int nameIndex = 0;
    int sunCost = 0;
    double frozenTime = 0.0;
    double frozenTimer = 0.0;

private:
    tool::Sprite origImage_{};
    double refreshTimer_ = 0.0;
    double cachedTimeSinceFrozen_ = 0.0;
    int cachedSunValue_ = 0;
    bool select_ = true;
    unsigned char baseAlpha_ = 255;
};

class MoveCard {
public:
    MoveCard(int x, int y, const std::string& cardName, const std::string& plantName, double scale = 0.78);

    bool checkMouseClick(int mx, int my) const;
    void update(int leftX, double currentTime);
    void draw() const;

    tool::IntRect rect{};
    std::string cardName;
    std::string plantName;

private:
    tool::Sprite origImage_{};
    tool::IntRect origRect_{};
    double moveTimer_ = 0.0;
    bool select_ = true;
};

class BaseBar {
public:
    virtual ~BaseBar() = default;
    virtual void update(double currentTime) = 0;
    virtual void draw() const = 0;
    virtual bool checkMenuBarClick(int mx, int my) const = 0;
    virtual std::optional<std::pair<std::string, int>> checkCardClick(int mx, int my) = 0;
    virtual void increaseSunValue(int value) { (void)value; }
    virtual void decreaseSunValue(int value) { (void)value; }
    virtual void setCardFrozenTime(const std::string& plantName) { (void)plantName; }
    virtual void deleteMoveCard(int index) { (void)index; }
    virtual int cardSunCost(int index) const { (void)index; return 0; }
};

class MenuBar : public BaseBar {
public:
    MenuBar(const std::vector<int>& cardList, int sunValue);

    void update(double currentTime) override;
    void draw() const override;
    bool checkMenuBarClick(int mx, int my) const override;
    std::optional<std::pair<std::string, int>> checkCardClick(int mx, int my) override;
    void increaseSunValue(int value) override { sunValue_ += value; }
    void decreaseSunValue(int value) override { sunValue_ -= value; }
    void setCardFrozenTime(const std::string& plantName) override;
    int cardSunCost(int index) const override;

    int sunValue() const { return sunValue_; }

private:
    tool::Sprite image_{};
    tool::IntRect rect_{};
    int sunValue_ = 0;
    int cardOffsetX_ = 32;
    double currentTime_ = 0.0;
    std::vector<Card> cardList_;
};

class MoveBar : public BaseBar {
public:
    explicit MoveBar(const std::vector<int>& cardPool);

    void update(double currentTime) override;
    void draw() const override;
    bool checkMenuBarClick(int mx, int my) const override;
    std::optional<std::pair<std::string, int>> checkCardClick(int mx, int my) override;
    void deleteMoveCard(int index) override;

private:
    bool createCard();

    tool::Sprite image_{};
    tool::IntRect rect_{};
    int cardStartX_ = 0;
    int cardEndX_ = 0;
    std::vector<int> cardPool_;
    std::vector<MoveCard> cardList_;
    double createTimer_ = 0.0;
    double currentTime_ = 0.0;
};

class Panel {
public:
    Panel(const std::vector<int>& cardList, int sunValue);

    void checkCardClick(int mx, int my);
    bool checkStartButtonClick(int mx, int my) const;
    std::vector<int> getSelectedCards() const;
    void draw() const;

private:
    void addCard(Card& card);
    void deleteCard(int index);

    tool::Sprite menuImage_{};
    tool::IntRect menuRect_{};
    tool::Sprite panelImage_{};
    tool::IntRect panelRect_{};
    tool::Sprite buttonImage_{};
    tool::IntRect buttonRect_{};
    int sunValue_ = 0;
    std::vector<Card> cardList_;
    std::vector<Card> selectedCards_;
    int selectedNum_ = 0;
};

} // namespace menubar
