    } else if (mode == "keys") {
        const int F6 = 0x75, F7 = 0x76, F8 = 0x77, NUM1 = 0x61;
        const auto close = [] { while (menuOpen()) tap(VK_BACK); };
        tap(F7); check(lastToast.find("ready") != std::string::npos, "a key without a cheat does nothing");
        tap(VK_F5); { Page &p = enter(mainPage(), "Player"); to(p, "Super jump"); }
        tap(F6); check(shows("Press a key for this"), "F6 asks for a key"); check(blocked.count(167), "and the game doesn't switch to Franklin");
        tap('W'); check(shows("Press a key for this") && lastToast.find("needs that key") != std::string::npos, "walking keys are refused");
        tap(F7); check(ini["Key118"] == "Player|Super jump" && ini["SuperJump"] != "1", "F7 is saved, and doesn't run yet"); check(shows("Super jump  [F7]"), "the row shows its key");
        close(); tap(F7); check(ini["SuperJump"] == "1" && lastToast == "Super jump: on" && !menuOpen(), "F7 turns it on with the menu closed"); check(blocked.count(168), "and the game doesn't switch to Trevor");
        tap(F7, 60); check(ini["SuperJump"] == "0" && lastToast == "Super jump: off", "once per press, however long you hold it");
        keys[VK_MENU] = true; tap(F7); check(ini["SuperJump"] == "0" && !blocked.count(168), "Alt+F7 still picks Trevor"); keys[VK_MENU] = false; run(3);
        tap(VK_F5); { Page &p = enter(mainPage(), "World"); to(p, "Weather"); } tap(F6); tap(NUM1); close(); tap(NUM1); check(lastToast == "Weather: Extra sunny", "a list goes to the next choice");
        tap(VK_F5); to(mainPage(), "CHAOS"); tap(F6); tap(F8); close(); tap(F8); check(chaosLeft() > 0, "CHAOS on a key"); tap(F8); check(!chaosLeft(), "and the same key stops it"); run(300);
        // From the search page, where letters are typed
        tap(VK_F5); { Page &p = enter(mainPage(), "Search everything"); type("super jump"); check(p.items.size() == 1 && p.items[0].label == "Super jump", "search still finds it"); }
        tap(F6); tap('J'); run(5); check(ini["KEY"].empty() && ini["Key74"] == "Player|Super jump" && ini["Key118"].empty(), "from a search it finds the real page, and moves the key");
        check(shows("Super jump  [J]"), "the letter wasn't typed into the search"); type("j"); check(ini["SuperJump"] == "0", "typing never runs a cheat"); while (menuOpen()) tap(VK_BACK, 1);
        tap('J'); check(ini["SuperJump"] == "1", "J runs it"); tap('J');
        // A page row opens the menu there
        tap(VK_F5); to(mainPage(), "Cars"); tap(F6); tap(F7); close(); tap(F7); check(menuOpen() && !shows("Story mode menu") && shows("Cars"), "a page on a key opens the menu there"); close();
        // Another cheat takes the key over
        tap(VK_F5); { Page &p = enter(mainPage(), "Player"); to(p, "God mode"); } tap(F6); tap(F7); check(lastToast == "F7 is now God mode. It was Cars.", "it says what the key was"); close(); { const bool was = invincible; tap(F7); run(3); check(invincible != was, "and runs the new one"); tap(F7); }
        tap(VK_F5); { Page &p = enter(mainPage(), "Your keys"); check(p.items.size() == 5, "your keys are listed"); to(p, "God mode"); tap(F6); tap(VK_BACK); run(3); check(menuOpen() && ini["Key118"].empty() && lastToast == "God mode has no key now.", "Backspace takes a key off and stays on the page"); }
        close(); { const bool was = invincible; tap(F7); run(3); check(invincible == was, "then the key does nothing"); }
        tap(VK_F5); { Page &p = enter(mainPage(), "Player"); to(p, "God mode"); } tap(F6); tap(F6); check(!shows("Press a key for this") && menuOpen(), "F6 again stops"); tap(F6); tap(VK_F5); run(2); tap(VK_F5); check(!shows("Press a key for this"), "closing the menu stops it too"); close();
        ini["Key119"] = "Player|Gone cheat"; keysLoad(); tap(F8); check(lastToast == "Gone cheat isn't in the menu right now.", "a cheat that's gone says so");
        if (argc > 2) { ini["Key119"].clear(); ini["Key118"] = "Player|God mode"; keysLoad(); tap(VK_F5); Page &p = enter(mainPage(), "Player"); save(std::string(argv[2]) + "/k_row.txt"); to(p, "Super jump"); tap(F6); save(std::string(argv[2]) + "/k_wait.txt"); }
