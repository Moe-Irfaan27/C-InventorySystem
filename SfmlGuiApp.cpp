#include "SfmlGuiApp.h"

#include "DiscountedProduct.h"
#include "OrderProcessor.h"
#include "TaxableProduct.h"

#include <algorithm>
#include <iomanip>
#include <numeric>
#include <sstream>

namespace {
constexpr float PAD = 18.f;
constexpr float ROW_H = 34.f;
constexpr float TAB_Y = 190.f;
constexpr float TAB_H = 40.f;
constexpr float PROD_TOP = 244.f;
constexpr float PROD_ROW2_Y = PROD_TOP + 50.f;
constexpr float ORDER_TOP = 244.f;

sf::Vector2f v2(float x, float y)
{
    return {x, y};
}
}

SfmlGuiApp::SfmlGuiApp()
    : window(sf::VideoMode({1600u, 940u}), "Inventory & Trading System - SFML"),
      fontLoaded(false),
      darkMode(true),
      tab(Tab::Products),
      viewMode(ViewMode::All),
      selectedProduct(-1),
      selectedOrder(-1),
      productScroll(0),
      orderScroll(0),
      modal(Modal::None),
      activeField(-1),
      addType("Taxable")
{
    window.setFramerateLimit(60);
    loadFont();
    inventory.loadDefaultProducts();
    refreshAll();
    statusText = "Ready. Beautiful SFML GUI with preserved inventory logic.";
}

void SfmlGuiApp::run()
{
    while (window.isOpen()) {
        handleEvents();
        draw();
    }
}

void SfmlGuiApp::loadFont()
{
    fontLoaded = tryFont("C:/Windows/Fonts/segoeui.ttf") ||
                 tryFont("C:/Windows/Fonts/arial.ttf") ||
                 tryFont("C:/Windows/Fonts/tahoma.ttf") ||
                 tryFont("segoeui.ttf") ||
                 tryFont("arial.ttf") ||
                 tryFont("tahoma.ttf");
}

bool SfmlGuiApp::tryFont(const std::string& path)
{
    return font.openFromFile(path);
}

SfmlGuiApp::Theme SfmlGuiApp::theme() const
{
    if (darkMode) {
        return {
            sf::Color(6, 10, 19), sf::Color(12, 20, 36), sf::Color(18, 28, 48), sf::Color(45, 63, 96),
            sf::Color(241, 245, 249), sf::Color(148, 163, 184), sf::Color(59, 130, 246), sf::Color(125, 211, 252),
            sf::Color(34, 197, 94), sf::Color(239, 68, 68), sf::Color(37, 99, 235, 120), sf::Color(9, 16, 30), sf::Color(2, 6, 23, 225)
        };
    }

    return {
        sf::Color(236, 242, 248), sf::Color(255, 255, 255), sf::Color(248, 250, 252), sf::Color(203, 213, 225),
        sf::Color(15, 23, 42), sf::Color(71, 85, 105), sf::Color(37, 99, 235), sf::Color(14, 165, 233),
        sf::Color(22, 163, 74), sf::Color(220, 38, 38), sf::Color(191, 219, 254, 175), sf::Color(255, 255, 255), sf::Color(51, 65, 85, 145)
    };
}

void SfmlGuiApp::refreshProducts()
{
    if (viewMode == ViewMode::Price) {
        products = inventory.getProductsSortedByPriceSnapshot();
    } else if (viewMode == ViewMode::Quantity) {
        products = inventory.getProductsSortedByQuantitySnapshot();
    } else {
        products = inventory.getAllProductsSnapshot();
        std::sort(products.begin(), products.end(), [](const auto& a, const auto& b) {
            return a->getId() < b->getId();
        });
    }

    if (selectedProduct >= static_cast<int>(products.size())) {
        selectedProduct = products.empty() ? -1 : 0;
    }
}

void SfmlGuiApp::refreshOrders()
{
    orders = inventory.getProcessedOrders();
    if (selectedOrder >= static_cast<int>(orders.size())) {
        selectedOrder = orders.empty() ? -1 : 0;
    }
}

void SfmlGuiApp::refreshAll()
{
    refreshProducts();
    refreshOrders();
}

void SfmlGuiApp::handleEvents()
{
    while (const std::optional<sf::Event> event = window.pollEvent()) {
        if (event->is<sf::Event::Closed>()) {
            window.close();
        } else if (const auto* resized = event->getIf<sf::Event::Resized>()) {
            window.setView(sf::View(sf::FloatRect(v2(0.f, 0.f), v2(static_cast<float>(resized->size.x), static_cast<float>(resized->size.y)))));
        } else if (const auto* mousePressed = event->getIf<sf::Event::MouseButtonPressed>()) {
            if (mousePressed->button == sf::Mouse::Button::Left) {
                onClick(static_cast<float>(mousePressed->position.x), static_cast<float>(mousePressed->position.y));
            }
        } else if (const auto* textEntered = event->getIf<sf::Event::TextEntered>()) {
            onText(textEntered->unicode);
        } else if (const auto* keyPressed = event->getIf<sf::Event::KeyPressed>()) {
            onKey(keyPressed->code);
        } else if (const auto* wheel = event->getIf<sf::Event::MouseWheelScrolled>()) {
            onScroll(wheel->delta, static_cast<float>(wheel->position.x), static_cast<float>(wheel->position.y));
        }
    }
}

bool SfmlGuiApp::in(float x, float y, const UiRect& r) const
{
    return x >= r.x && x <= r.x + r.w && y >= r.y && y <= r.y + r.h;
}

void SfmlGuiApp::onClick(float x, float y)
{
    const float w = static_cast<float>(window.getSize().x);

    if (modal != Modal::None) {
        float panelW = 620.f;
        float panelH = 500.f;

        if (modal == Modal::Message) panelH = 250.f;
        else if (modal == Modal::ConfirmRemove) panelH = 260.f;
        else if (modal == Modal::AddProduct) panelH = 500.f;
        else if (modal == Modal::ProcessOrders) panelH = 420.f;
        else if (modal == Modal::SearchId || modal == Modal::SearchName) panelH = 250.f;

        UiRect panel{(w - panelW) / 2.f, 180.f, panelW, panelH};

        activeField = -1;
        for (int i = 0; i < static_cast<int>(modalFields.size()); ++i) {
            if (in(x, y, modalFields[i].rect)) {
                activeField = i;
                return;
            }
        }

        Button ok{
            {panel.x + panel.w - 280.f, panel.y + panel.h - 60.f, 120.f, 40.f},
            modal == Modal::ProcessOrders ? "Run" :
            modal == Modal::Message ? "Close" :
            modal == Modal::ConfirmRemove ? "Remove" : "Confirm",
            modal != Modal::ConfirmRemove,
            modal == Modal::ConfirmRemove
        };

        Button cancel{
            {panel.x + panel.w - 140.f, panel.y + panel.h - 60.f, 120.f, 40.f},
            modal == Modal::Message ? "Okay" : "Cancel"
        };

        if (modal == Modal::AddProduct) {
            UiRect typeRect{panel.x + 24.f, panel.y + 78.f, 180.f, 38.f};
            if (in(x, y, typeRect)) {
                addType = (addType == "Taxable") ? "Discounted" : "Taxable";
                modalFields[4].label = (addType == "Taxable") ? "Tax rate (0.0 - 1.0)" : "Discount % (0 - 100)";
                modalFields[4].placeholder = (addType == "Taxable") ? "e.g. 0.15" : "e.g. 20";
                return;
            }
        }

        if (in(x, y, ok.rect)) {
            submitModal();
            return;
        }

        if (in(x, y, cancel.rect)) {
            closeModal();
            return;
        }

        return;
    }

    Button themeBtn{{w - 210.f, 28.f, 180.f, 40.f}, darkMode ? "Switch to Light" : "Switch to Dark"};
    if (in(x, y, themeBtn.rect)) {
        darkMode = !darkMode;
        statusText = darkMode ? "Dark mode enabled." : "Light mode enabled.";
        return;
    }

    UiRect productsTab{PAD, TAB_Y, 160.f, TAB_H};
    UiRect ordersTab{PAD + 170.f, TAB_Y, 160.f, TAB_H};
    if (in(x, y, productsTab)) { tab = Tab::Products; return; }
    if (in(x, y, ordersTab)) { tab = Tab::Orders; return; }

    if (tab == Tab::Products) {
        const float top = PROD_TOP;
        const float gap = 10.f;
        const float smallW = 150.f;
        const float actionW = 180.f;
        const float row2Y = top + 50.f;

        std::vector<Button> buttons = {
            {{PAD, top, smallW, 40.f}, "Display All"},
            {{PAD + (smallW + gap), top, smallW, 40.f}, "Sort by Price"},
            {{PAD + 2 * (smallW + gap), top, smallW, 40.f}, "Sort by Quantity"},
            {{PAD + 3 * (smallW + gap), top, smallW, 40.f}, "Search by ID"},
            {{PAD + 4 * (smallW + gap), top, smallW, 40.f}, "Search by Name"},

            {{PAD, row2Y, actionW, 40.f}, "Add Product", true},
            {{PAD + actionW + gap, row2Y, actionW, 40.f}, "Remove Selected", false, true},
            {{PAD + 2 * (actionW + gap), row2Y, actionW, 40.f}, "Refresh"}
        };

        for (int i = 0; i < static_cast<int>(buttons.size()); ++i) {
            if (!in(x, y, buttons[i].rect)) continue;
            switch (i) {
                case 0: displayAll(); break;
                case 1: sortPrice(); break;
                case 2: sortQuantity(); break;
                case 3: openSearchIdModal(); break;
                case 4: openSearchNameModal(); break;
                case 5: openAddModal(); break;
                case 6: removeSelected(); break;
                case 7: refreshAll(); statusText = "Products refreshed."; break;
            }
            return;
        }

        if (in(x, y, productTableRect)) {
            const int visible = std::max(1, static_cast<int>((productTableRect.h - 52.f) / ROW_H));
            const int idx = productScroll + static_cast<int>((y - (productTableRect.y + 44.f)) / ROW_H);
            if (idx >= 0 && idx < static_cast<int>(products.size()) && idx < productScroll + visible) {
                selectedProduct = idx;
                statusText = "Selected product #" + std::to_string(products[idx]->getId()) + ".";
            }
        }
    } else {
        Button process{{PAD, ORDER_TOP, 190.f, 40.f}, "Process Orders", true};
        Button exportBtn{{PAD + 202.f, ORDER_TOP, 190.f, 40.f}, "Export CSV"};

        if (in(x, y, process.rect)) {
            openProcessModal();
            return;
        }

        if (in(x, y, exportBtn.rect)) {
            exportOrders();
            return;
        }

        if (in(x, y, orderTableRect)) {
            const int visible = std::max(1, static_cast<int>((orderTableRect.h - 52.f) / ROW_H));
            const int idx = orderScroll + static_cast<int>((y - (orderTableRect.y + 44.f)) / ROW_H);

            if (idx >= 0 && idx < static_cast<int>(orders.size()) && idx < orderScroll + visible) {
                selectedOrder = idx;
                statusText = orders[idx].getStatus() == OrderStatus::FAILED
                    ? ("Failed order reason: " + orders[idx].getFailureReason())
                    : ("Selected order #" + std::to_string(orders[idx].getOrderId()) + ".");
            }
        }
    }
}

void SfmlGuiApp::onText(char32_t ch)
{
    if (modal == Modal::None || modal == Modal::Message || modal == Modal::ConfirmRemove ||
        activeField < 0 || activeField >= static_cast<int>(modalFields.size())) {
        return;
    }

    if (ch >= 32 && ch <= 126) {
        modalFields[activeField].value.push_back(static_cast<char>(ch));
    }
}

void SfmlGuiApp::onKey(sf::Keyboard::Key key)
{
    if (modal == Modal::None) return;

    if (key == sf::Keyboard::Key::Escape) { closeModal(); return; }
    if (key == sf::Keyboard::Key::Enter) { submitModal(); return; }

    if ((modal == Modal::Message || modal == Modal::ConfirmRemove) && key != sf::Keyboard::Key::Enter) {
        return;
    }

    if (key == sf::Keyboard::Key::Backspace && activeField >= 0 && activeField < static_cast<int>(modalFields.size()) && !modalFields[activeField].value.empty()) {
        modalFields[activeField].value.pop_back();
    }
    if (key == sf::Keyboard::Key::Tab && !modalFields.empty()) {
        activeField = (activeField + 1 + static_cast<int>(modalFields.size())) % static_cast<int>(modalFields.size());
    }
}

void SfmlGuiApp::onScroll(float delta, float x, float y)
{
    if (modal != Modal::None) return;

    if (tab == Tab::Products && in(x, y, productTableRect)) {
        const int visible = std::max(1, static_cast<int>((productTableRect.h - 52.f) / ROW_H));
        const int maxOffset = std::max(0, static_cast<int>(products.size()) - visible);
        productScroll -= static_cast<int>(delta);
        productScroll = std::clamp(productScroll, 0, maxOffset);
    } else if (tab == Tab::Orders && in(x, y, orderTableRect)) {
        const int visible = std::max(1, static_cast<int>((orderTableRect.h - 52.f) / ROW_H));
        const int maxOffset = std::max(0, static_cast<int>(orders.size()) - visible);
        orderScroll -= static_cast<int>(delta);
        orderScroll = std::clamp(orderScroll, 0, maxOffset);
    }
}

void SfmlGuiApp::drawPanel(float x, float y, float w, float h, sf::Color fill, sf::Color border, float outline)
{
    sf::RectangleShape rect(v2(w, h));
    rect.setPosition(v2(x, y));
    rect.setFillColor(fill);
    rect.setOutlineThickness(outline);
    rect.setOutlineColor(border);
    window.draw(rect);
}

void SfmlGuiApp::drawText(const std::string& s, float x, float y, unsigned size, sf::Color c, bool bold)
{
    if (!fontLoaded) return;

    sf::Text text(font, s, size);
    text.setFillColor(c);
    if (bold) {
        text.setStyle(sf::Text::Bold);
    }
    text.setPosition(v2(x, y));
    window.draw(text);
}

std::string SfmlGuiApp::money(double v) const
{
    std::ostringstream ss;
    ss << "R" << std::fixed << std::setprecision(2) << v;
    return ss.str();
}

void SfmlGuiApp::drawButton(const Button& b, const Theme& t)
{
    const sf::Color fill = b.primary ? t.accent : (b.danger ? sf::Color(127, 29, 29) : t.panel);
    const sf::Color border = b.danger ? t.danger : (b.primary ? t.accent2 : t.border);
    const sf::Color textColor = b.primary || b.danger ? sf::Color::White : t.text;

    drawPanel(b.rect.x, b.rect.y, b.rect.w, b.rect.h, fill, border, 1.2f);
    drawText(b.label, b.rect.x + 14.f, b.rect.y + 9.f, 15, textColor, b.primary);
}

void SfmlGuiApp::drawInput(const InputField& f, const Theme& t, bool active)
{
    drawPanel(f.rect.x, f.rect.y, f.rect.w, f.rect.h, t.input, active ? t.accent2 : t.border, active ? 2.f : 1.f);
    drawText(f.label, f.rect.x, f.rect.y - 18.f, 13, t.muted);
    drawText(f.value.empty() ? f.placeholder : f.value, f.rect.x + 12.f, f.rect.y + 8.f, 15, f.value.empty() ? t.muted : t.text);
}

void SfmlGuiApp::drawHeader(const Theme& t, float w)
{
    drawPanel(PAD, PAD, w - 2 * PAD, 110.f, t.panel, t.border, 1.2f);
    drawText("Inventory & Trading System", PAD + 24.f, PAD + 12.f, 30, t.text, true);

    drawButton({{w - 210.f, 28.f, 180.f, 40.f}, darkMode ? "Switch to Light" : "Switch to Dark"}, t);
}

void SfmlGuiApp::drawCards(const Theme& t, float w)
{
    const int orderCount = static_cast<int>(orders.size());
    const int success = static_cast<int>(std::count_if(orders.begin(), orders.end(), [](const Order& o) {
        return o.getStatus() == OrderStatus::SUCCESS;
    }));
    const int failed = orderCount - success;
    const double revenue = std::accumulate(orders.begin(), orders.end(), 0.0, [](double total, const Order& o) {
        return total + o.getTotalPrice();
    });

    std::vector<std::pair<std::string, std::string>> cards = {
        {"Products", std::to_string(inventory.getProductCount())},
        {"Orders", std::to_string(orderCount)},
        {"Revenue", money(revenue)},
        {"Success", std::to_string(success)},
        {"Failed", std::to_string(failed)},
        {"Selected", selectedProduct >= 0 && selectedProduct < static_cast<int>(products.size()) ? products[selectedProduct]->getName() : "None"}
    };

    const float gap = 12.f;
    const float y = 104.f;
    const float cw = (w - 2 * PAD - 5 * gap) / 6.f;
    for (int i = 0; i < 6; ++i) {
        const float x = PAD + i * (cw + gap);
        drawPanel(x, y, cw, 76.f, t.card, t.border, 1.2f);
        drawText(cards[i].first, x + 14.f, y + 10.f, 13, t.muted);
        drawText(cards[i].second, x + 14.f, y + 34.f, 22, t.text, true);
    }
}

void SfmlGuiApp::drawProducts(const Theme& t, float w, float h)
{
    const float top = PROD_TOP;
    const float gap = 10.f;
    const float smallW = 150.f;
    const float actionW = 180.f;
    const float row2Y = top + 50.f;

    const std::vector<Button> buttons = {
        {{PAD, top, smallW, 40.f}, "Display All"},
        {{PAD + (smallW + gap), top, smallW, 40.f}, "Sort by Price"},
        {{PAD + 2 * (smallW + gap), top, smallW, 40.f}, "Sort by Quantity"},
        {{PAD + 3 * (smallW + gap), top, smallW, 40.f}, "Search by ID"},
        {{PAD + 4 * (smallW + gap), top, smallW, 40.f}, "Search by Name"},

        {{PAD, row2Y, actionW, 40.f}, "Add Product", true},
        {{PAD + actionW + gap, row2Y, actionW, 40.f}, "Remove Selected", false, true},
        {{PAD + 2 * (actionW + gap), row2Y, actionW, 40.f}, "Refresh"}
    };

    for (const auto& button : buttons) drawButton(button, t);

    productTableRect = {PAD, row2Y + 60.f, w - 2 * PAD, h - (row2Y + 60.f) - 20.f};
    drawPanel(productTableRect.x, productTableRect.y, productTableRect.w, productTableRect.h, t.panel, t.border, 1.2f);

    const std::vector<std::string> headers = {"ID", "Product Name", "Base", "Stock", "Final", "Type"};
    const std::vector<float> cols = {90.f, productTableRect.w * 0.38f, 130.f, 95.f, 130.f, 110.f};
    drawPanel(productTableRect.x + 10.f, productTableRect.y + 10.f, productTableRect.w - 20.f, 28.f, t.input, t.border);

    float cx = productTableRect.x + 20.f;
    for (std::size_t i = 0; i < headers.size(); ++i) {
        drawText(headers[i], cx, productTableRect.y + 14.f, 14, t.accent2, true);
        cx += cols[i];
    }

    const int visible = std::max(1, static_cast<int>((productTableRect.h - 52.f) / ROW_H));
    const int start = std::min(productScroll, std::max(0, static_cast<int>(products.size()) - visible));
    const int end = std::min(static_cast<int>(products.size()), start + visible);

    for (int i = start; i < end; ++i) {
        const float rowY = productTableRect.y + 44.f + (i - start) * ROW_H;
        const sf::Color fill = (i == selectedProduct) ? t.selection : ((i % 2 == 0) ? t.panel : t.card);
        drawPanel(productTableRect.x + 10.f, rowY, productTableRect.w - 20.f, ROW_H - 4.f, fill, (i == selectedProduct) ? t.accent : t.border);

        cx = productTableRect.x + 20.f;
        const std::vector<std::string> values = {
            std::to_string(products[i]->getId()),
            products[i]->getName(),
            money(products[i]->getPrice()),
            std::to_string(products[i]->getQuantity()),
            money(products[i]->calculateFinalPrice()),
            products[i]->getType()
        };
        for (std::size_t c = 0; c < values.size(); ++c) {
            drawText(values[c], cx, rowY + 7.f, 14, t.text);
            cx += cols[c];
        }
    }

    drawText("Use the buttons above to display, sort, search, add, remove, and refresh products.",
             productTableRect.x + 12.f, productTableRect.y + productTableRect.h - 26.f, 14, t.muted);
}

void SfmlGuiApp::drawOrders(const Theme& t, float w, float h)
{
    drawButton({{PAD, ORDER_TOP, 190.f, 40.f}, "Process Orders", true}, t);
    drawButton({{PAD + 202.f, ORDER_TOP, 190.f, 40.f}, "Export CSV"}, t);

    orderTableRect = {PAD, ORDER_TOP + 54.f, w - 2 * PAD, h - (ORDER_TOP + 126.f)};
    drawPanel(orderTableRect.x, orderTableRect.y, orderTableRect.w, orderTableRect.h, t.panel, t.border, 1.2f);

    const std::vector<std::string> headers = {"Order", "Product", "Qty", "Status", "Total", "Thread", "Failure reason"};
    const std::vector<float> cols = {90.f, 90.f, 70.f, 90.f, 120.f, 130.f, orderTableRect.w - 610.f};
    drawPanel(orderTableRect.x + 10.f, orderTableRect.y + 10.f, orderTableRect.w - 20.f, 28.f, t.input, t.border);

    float cx = orderTableRect.x + 20.f;
    for (std::size_t i = 0; i < headers.size(); ++i) {
        drawText(headers[i], cx, orderTableRect.y + 14.f, 14, t.accent2, true);
        cx += cols[i];
    }

    const int visible = std::max(1, static_cast<int>((orderTableRect.h - 52.f) / ROW_H));
    const int start = std::min(orderScroll, std::max(0, static_cast<int>(orders.size()) - visible));
    const int end = std::min(static_cast<int>(orders.size()), start + visible);

    for (int i = start; i < end; ++i) {
        const float rowY = orderTableRect.y + 44.f + (i - start) * ROW_H;
        const bool failed = orders[i].getStatus() == OrderStatus::FAILED;
        const sf::Color fill = (i == selectedOrder)
            ? t.selection
            : (failed ? sf::Color(t.danger.r, t.danger.g, t.danger.b, 40) : ((i % 2 == 0) ? t.panel : t.card));
        drawPanel(orderTableRect.x + 10.f, rowY, orderTableRect.w - 20.f, ROW_H - 4.f, fill, failed ? t.danger : t.border);

        cx = orderTableRect.x + 20.f;
        const std::vector<std::string> values = {
            std::to_string(orders[i].getOrderId()),
            std::to_string(orders[i].getProductId()),
            std::to_string(orders[i].getQuantityRequested()),
            orders[i].getStatusString(),
            money(orders[i].getTotalPrice()),
            orders[i].getThreadInfo(),
            orders[i].getFailureReason().empty() ? "-" : orders[i].getFailureReason()
        };
        for (std::size_t c = 0; c < values.size(); ++c) {
            drawText(values[c], cx, rowY + 7.f, 14, (failed && c == 3) ? t.danger : t.text);
            cx += cols[c];
        }
    }

    drawText("Failed orders are highlighted in red and the reason is shown in the last column.",
             orderTableRect.x + 12.f, orderTableRect.y + orderTableRect.h - 26.f, 14, t.muted);
}

void SfmlGuiApp::drawModal(const Theme& t, float w, float h)
{
    sf::RectangleShape overlay(v2(w, h));
    overlay.setFillColor(t.overlay);
    window.draw(overlay);

    float panelW = 620.f;
    float panelH = 500.f;

    if (modal == Modal::Message) panelH = 250.f;
    else if (modal == Modal::ConfirmRemove) panelH = 260.f;
    else if (modal == Modal::ProcessOrders) panelH = 420.f;
    else if (modal == Modal::SearchId || modal == Modal::SearchName) panelH = 250.f;

    UiRect panel{(w - panelW) / 2.f, 180.f, panelW, panelH};
    drawPanel(panel.x, panel.y, panel.w, panel.h, t.panel, t.border, 1.4f);
    drawText(modalTitle, panel.x + 24.f, panel.y + 18.f, 24, t.text, true);
    drawText(modalText, panel.x + 24.f, panel.y + 54.f, 15, t.muted);

    if (modal == Modal::AddProduct) {
        drawButton({{panel.x + 24.f, panel.y + 78.f, 180.f, 38.f}, "Type: " + addType, true}, t);
    }

    for (int i = 0; i < static_cast<int>(modalFields.size()); ++i) {
        drawInput(modalFields[i], t, i == activeField);
    }

    const Button confirmBtn{
        {panel.x + panel.w - 280.f, panel.y + panel.h - 60.f, 120.f, 40.f},
        modal == Modal::ProcessOrders ? "Run" :
        modal == Modal::Message ? "Close" :
        modal == Modal::ConfirmRemove ? "Remove" : "Confirm",
        modal != Modal::ConfirmRemove,
        modal == Modal::ConfirmRemove
    };

    const Button cancelBtn{
        {panel.x + panel.w - 140.f, panel.y + panel.h - 60.f, 120.f, 40.f},
        modal == Modal::Message ? "Okay" : "Cancel"
    };

    drawButton(confirmBtn, t);
    drawButton(cancelBtn, t);
}

void SfmlGuiApp::draw()
{
    const Theme t = theme();
    const float w = static_cast<float>(window.getSize().x);
    const float h = static_cast<float>(window.getSize().y);

    window.clear(t.bg);
    drawHeader(t, w);
    drawCards(t, w);
    drawButton({{PAD, TAB_Y, 160.f, TAB_H}, "Products", tab == Tab::Products}, t);
    drawButton({{PAD + 170.f, TAB_Y, 160.f, TAB_H}, "Orders", tab == Tab::Orders}, t);

    if (tab == Tab::Products) {
        drawProducts(t, w, h);
    } else {
        drawOrders(t, w, h);
    }

    if (modal != Modal::None) {
        drawModal(t, w, h);
    }

    if (!fontLoaded) {
        drawPanel(w - 420.f, h - 80.f, 390.f, 52.f, t.panel, t.border);
        drawText("Font not found. Put segoeui.ttf or arial.ttf beside the executable.", w - 408.f, h - 64.f, 13, t.muted);
    }

    window.display();
}

void SfmlGuiApp::displayAll()
{
    viewMode = ViewMode::All;
    refreshProducts();
    statusText = "Displaying all products.";
}

void SfmlGuiApp::sortPrice()
{
    viewMode = ViewMode::Price;
    refreshProducts();
    statusText = "Products sorted by price.";
}

void SfmlGuiApp::sortQuantity()
{
    viewMode = ViewMode::Quantity;
    refreshProducts();
    statusText = "Products sorted by quantity.";
}

void SfmlGuiApp::submitSearchId()
{
    try {
        const int id = std::stoi(modalFields[0].value);
        auto product = inventory.searchById(id);
        if (!product) {
            showMessage("Product Not Found", "No product with that ID exists.");
            return;
        }
        products = {product};
        selectedProduct = 0;
        productScroll = 0;
        closeModal();
        statusText = "Found product ID " + std::to_string(id) + ".";
    } catch (...) {
        showMessage("Invalid ID", "Please enter a valid integer product ID.");
    }
}

void SfmlGuiApp::submitSearchName()
{
    const std::string term = modalFields[0].value;
    if (term.empty()) {
        showMessage("Missing Search Text", "Please type a product name or part of it.");
        return;
    }

    auto product = inventory.searchByName(term);
    if (!product) {
        showMessage("Product Not Found", "No matching product was found.");
        return;
    }

    products = {product};
    selectedProduct = 0;
    productScroll = 0;
    closeModal();
    statusText = "Found product matching \"" + term + "\".";
}

void SfmlGuiApp::submitAddProduct()
{
    try {
        const int id = std::stoi(modalFields[0].value);
        const std::string name = modalFields[1].value;
        const double price = std::stod(modalFields[2].value);
        const int qty = std::stoi(modalFields[3].value);
        const double extra = std::stod(modalFields[4].value);

        if (id <= 0) { showMessage("Invalid Product ID", "Product ID must be a positive integer."); return; }
        if (name.empty()) { showMessage("Missing Product Name", "Please enter a product name."); return; }
        if (price < 0.0 || qty < 0) { showMessage("Invalid Values", "Base price and quantity must be non-negative."); return; }

        std::shared_ptr<Product> product;
        if (addType == "Taxable") {
            if (extra < 0.0 || extra > 1.0) { showMessage("Invalid Tax Rate", "Tax rate must be between 0.0 and 1.0."); return; }
            product = std::make_shared<TaxableProduct>(id, name, price, qty, extra);
        } else {
            if (extra < 0.0 || extra > 100.0) { showMessage("Invalid Discount", "Discount must be between 0 and 100."); return; }
            product = std::make_shared<DiscountedProduct>(id, name, price, qty, extra);
        }

        if (!inventory.addProduct(product)) {
            showMessage("Duplicate Product ID", "That product ID already exists.");
            return;
        }

        closeModal();
        refreshAll();
        statusText = "Added product \"" + name + "\" successfully.";
    } catch (...) {
        showMessage("Invalid Input", "Enter valid numeric values for ID, price, quantity, and tax/discount.");
    }
}

void SfmlGuiApp::removeSelected()
{
    if (selectedProduct < 0 || selectedProduct >= static_cast<int>(products.size())) {
        showMessage("No Product Selected", "Select a product row first.");
        return;
    }

    openRemoveConfirmModal();
}

void SfmlGuiApp::openRemoveConfirmModal()
{
    if (selectedProduct < 0 || selectedProduct >= static_cast<int>(products.size())) {
        showMessage("No Product Selected", "Select a product row first.");
        return;
    }

    modal = Modal::ConfirmRemove;
    modalTitle = "Confirm Removal";
    modalText = "Are you sure you want to remove \"" + products[selectedProduct]->getName() + "\"?";
    modalFields.clear();
    activeField = -1;
}

void SfmlGuiApp::confirmRemoveSelected()
{
    if (selectedProduct < 0 || selectedProduct >= static_cast<int>(products.size())) {
        showMessage("No Product Selected", "Select a product row first.");
        return;
    }

    const std::string name = products[selectedProduct]->getName();
    if (!inventory.removeProduct(products[selectedProduct]->getId())) {
        showMessage("Remove Failed", "The selected product could not be removed.");
        return;
    }

    closeModal();
    refreshAll();
    statusText = "Removed product \"" + name + "\".";
}
void SfmlGuiApp::submitProcessOrders()
{
    try {
        const int threads = std::max(ThreadConfig::MIN_THREADS, std::stoi(modalFields[0].value));
        const int perThread = std::max(ThreadConfig::MIN_PER_THREAD, std::stoi(modalFields[1].value));
        closeModal();

        OrderProcessor processor(inventory, threads, perThread);
        processor.processAllOrders();
        refreshAll();
        tab = Tab::Orders;
        statusText = "Concurrent order processing completed.";
        showMessage("Processing Complete", "Orders were processed. Failed orders are highlighted and the reason is shown.");
    } catch (...) {
        showMessage("Invalid Numbers", "Please enter valid integer values for threads and orders per thread.");
    }
}
void SfmlGuiApp::exportOrders()
{
    if (orders.empty()) {
        showMessage("No Orders Yet", "Process some orders first, then export them.");
        return;
    }
    inventory.logOrdersToFile("orders_log.csv");
    statusText = "Orders exported to orders_log.csv.";
    showMessage("Export Complete", "Orders were exported to orders_log.csv in the working directory.");
}
void SfmlGuiApp::showMessage(const std::string& title, const std::string& body)
{
    modal = Modal::Message;
    modalTitle = title;
    modalText = body;
    modalFields.clear();
    activeField = -1;
}
void SfmlGuiApp::openAddModal()
{
    modal = Modal::AddProduct;
    modalTitle = "Add New Product";
    modalText = "Populate the popup form to create a new product.";
    addType = "Taxable";
    const float left = static_cast<float>(window.getSize().x) / 2.f - 286.f;
    modalFields = {
        {"Product ID", "", "e.g. 201", {left, 330.f, 572.f, 38.f}},
        {"Product Name", "", "e.g. Mechanical Keyboard", {left, 384.f, 572.f, 38.f}},
        {"Base Price", "", "e.g. 1499.99", {left, 438.f, 572.f, 38.f}},
        {"Quantity", "", "e.g. 25", {left, 492.f, 572.f, 38.f}},
        {"Tax rate (0.0 - 1.0)", "", "e.g. 0.15", {left, 546.f, 572.f, 38.f}}
    };
    activeField = 0;
}
void SfmlGuiApp::openSearchIdModal()
{
    modal = Modal::SearchId;
    modalTitle = "Search Product by ID";
    modalText = "Enter a product ID.";
    const float left = static_cast<float>(window.getSize().x) / 2.f - 286.f;
    modalFields = {{"Product ID", "", "e.g. 101", {left, 286.f, 572.f, 38.f}}};
    activeField = 0;
}
void SfmlGuiApp::openSearchNameModal()
{
    modal = Modal::SearchName;
    modalTitle = "Search Product by Name";
    modalText = "Enter a full name or part of it.";
    const float left = static_cast<float>(window.getSize().x) / 2.f - 286.f;
    modalFields = {{"Product Name", "", "e.g. Router", {left, 286.f, 572.f, 38.f}}};
    activeField = 0;
}
void SfmlGuiApp::openProcessModal()
{
    modal = Modal::ProcessOrders;
    modalTitle = "Process Concurrent Orders";
    modalText = "Choose thread count and orders per thread.";
    const float left = static_cast<float>(window.getSize().x) / 2.f - 286.f;
    modalFields = {
        {"Number of Threads", std::to_string(ThreadConfig::MIN_THREADS), "5", {left, 286.f, 572.f, 38.f}},
        {"Orders per Thread", std::to_string(ThreadConfig::MIN_PER_THREAD), "4", {left, 340.f, 572.f, 38.f}}
    };
    activeField = 0;
}
void SfmlGuiApp::closeModal()
{
    modal = Modal::None;
    modalFields.clear();
    activeField = -1;
}
void SfmlGuiApp::submitModal()
{
    switch (modal) {
        case Modal::AddProduct: submitAddProduct(); break;
        case Modal::SearchId: submitSearchId(); break;
        case Modal::SearchName: submitSearchName(); break;
        case Modal::ProcessOrders: submitProcessOrders(); break;
        case Modal::Message: closeModal(); break;
        case Modal::ConfirmRemove: confirmRemoveSelected(); break;
        case Modal::None: default: break;
    }}