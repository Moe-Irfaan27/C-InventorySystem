#ifndef SFML_GUI_APP_H
#define SFML_GUI_APP_H

#include <SFML/Graphics.hpp>
#include <memory>
#include <string>
#include <vector>

#include "Inventory.h"

class SfmlGuiApp {
public:
    SfmlGuiApp();
    void run();

private:
    enum class Tab { Products, Orders };
    enum class ViewMode { All, Price, Quantity };
    enum class Modal { None, AddProduct, SearchId, SearchName, ProcessOrders, Message, ConfirmRemove };

    struct UiRect {
        float x{}, y{}, w{}, h{};
    };

    struct Theme {
        sf::Color bg, panel, card, border, text, muted, accent, accent2, success, danger, selection, input, overlay;
    };

    struct Button {
        UiRect rect;
        std::string label;
        bool primary = false;
        bool danger = false;
    };

    struct InputField {
        std::string label, value, placeholder;
        UiRect rect;
    };

    sf::RenderWindow window;
    sf::Font font;
    bool fontLoaded;
    bool darkMode;

    Inventory inventory;
    Tab tab;
    ViewMode viewMode;

    std::vector<std::shared_ptr<Product>> products;
    std::vector<Order> orders;

    int selectedProduct;
    int selectedOrder;
    int productScroll;
    int orderScroll;

    Modal modal;
    std::string modalTitle;
    std::string modalText;
    std::vector<InputField> modalFields;
    int activeField;
    std::string addType;
    std::string statusText;

    UiRect productTableRect;
    UiRect orderTableRect;

    void loadFont();
    bool tryFont(const std::string& path);
    Theme theme() const;
    void refreshProducts();
    void refreshOrders();
    void refreshAll();

    void handleEvents();
    void onClick(float x, float y);
    void onText(char32_t ch);
    void onKey(sf::Keyboard::Key key);
    void onScroll(float delta, float x, float y);

    void draw();
    void drawHeader(const Theme& t, float w);
    void drawCards(const Theme& t, float w);
    void drawProducts(const Theme& t, float w, float h);
    void drawOrders(const Theme& t, float w, float h);
    void drawButton(const Button& b, const Theme& t);
    void drawInput(const InputField& f, const Theme& t, bool active);
    void drawModal(const Theme& t, float w, float h);
    void drawPanel(float x, float y, float w, float h, sf::Color fill, sf::Color border, float outline = 1.f);
    void drawText(const std::string& s, float x, float y, unsigned size, sf::Color c, bool bold = false);
    bool in(float x, float y, const UiRect& r) const;
    std::string money(double v) const;

    void displayAll();
    void sortPrice();
    void sortQuantity();
    void removeSelected();
    void confirmRemoveSelected();
    void exportOrders();
    void showMessage(const std::string& title, const std::string& body);
    void openAddModal();
    void openSearchIdModal();
    void openSearchNameModal();
    void openProcessModal();
    void openRemoveConfirmModal();
    void closeModal();
    void submitModal();
    void submitSearchId();
    void submitSearchName();
    void submitAddProduct();
    void submitProcessOrders();
};

#endif