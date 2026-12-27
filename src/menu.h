#pragma once
#include <functional>
#include <string>
#include <vector>
struct Page;
struct Item {
    enum Kind { Action, Toggle, Choice, Link } kind = Action;
    std::string label, hint, tag;
    std::function<void()> run;                 // Action, or after a Toggle or Choice changes
    bool *on = nullptr;
    int *index = nullptr;
    std::vector<std::string> options;
    bool applyOnEnter = false;                 // Choice: only run on Enter, not while scrolling through
    Page *link = nullptr;
    bool danger = false;
};
struct Page {
    std::string title;
    std::vector<Item> items;
    std::function<void(Page &)> open;          // fills the page just before it shows
    bool typing = false;                       // letters go into `text`, then `open` runs again
    std::string text, prompt = "Search: ", empty = "Type a car name";
    int sel = 0, top = 0;
    Page *parent = nullptr;
};
Item action(std::string label, std::string hint, std::function<void()> run);
Item toggle(std::string label, std::string hint, bool *on, std::function<void()> run = {});
Item choice(std::string label, std::string hint, int *index, std::vector<std::string> options, std::function<void()> run, bool onEnter = false);
Item link(std::string label, std::string hint, Page *page);

void toast(const std::string &text);
const std::vector<std::string> &toastLog();    // the last ten, newest first
void frame();                                  // draws, runs active cheats, then lets the game run one frame
void menuInput();
void menuDraw();
bool menuOpen();
void menuShow(Page &page);                      // opens straight to this page
void menuPress(Page &page, int row);            // what choosing that row does, from anywhere
bool menuTyping();                             // letters are going into the search box
void drawText(const std::string &text, float x, float y, float scale, int font, int r, int g, int b, int a, int align = 0);
