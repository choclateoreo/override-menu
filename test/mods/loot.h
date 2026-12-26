    } else if (mode == "loot") {
        static int things = 1; static float health;
        fakes[id::GET_CLOSEST_OBJECT_OF_TYPE] = [] { ret(things); };
        static int hides, shown; hides = shown = 0; fakes[id::CREATE_MODEL_HIDE] = [] { ++hides; }; fakes[id::REMOVE_MODEL_HIDE] = [] { ++shown; };
        tap(VK_F5); enter(enter(mainPage(), "GTA 6 mode"), "GTA 6 mode"); while (menuOpen()) tap(VK_BACK);
        canSee = false; myX = 10; myY = 20; myZ = 30; mySpeed = 0; cash_ = 6000;
        things = 0; run(60); check(!shows("Take it"), "nothing around, no prompt");
        things = 101; run(60); check(shows("Take it") || shows("Empty the register"), "a loose thing can be taken");
        mySpeed = 3; run(60); check(!shows("Take it"), "not while you walk"); mySpeed = 0; run(60);
        tap('E'); run(5); check(ini["ModLootBag"].find_first_of("123456789") != std::string::npos, "it goes in the bag");
        check(hides == 1, "and it's gone from the world");
        things = 0;
        { Page &p = into("Loot and bags"); to(p, "Buy bigger bag"); tap(VK_RETURN); check(ini["ModLootSize"] == "1" && cash_ == 5500, "a duffel costs $500"); while (menuOpen()) tap(VK_BACK); }
        run(60); check(entities.size() == 1, "the bag is on your back");
        { Page &p = into("Loot and bags"); Page &b = enter(p, "Your bag"); check(b.items.size() == 2, "one thing listed"); tap(VK_RIGHT); tap(VK_RIGHT); tap(VK_RETURN); check(lastToast.find("Stand at") == 0, "no storing out here"); while (menuOpen()) tap(VK_BACK); }
        myX = 182.8f; myY = -1319.3f; myZ = 29.3f; run(60); check(shows("Sell the bag"), "a pawn shop buys");
        { const int had = cash_; tap('E'); run(5); check(cash_ > had && ini["ModLootBag"] == std::string(25, '0'), "and pays"); }
        run(60); check(entities.empty(), "an empty bag comes off");
        myX = -813.6f; myY = 179.4f; myZ = 72.2f; things = 101; run(60);
        check(!shows("Open your stash"), "nothing to store, no prompt");
        myX = 500; myY = 500; run(60); tap('E'); run(5); things = 0;
        myX = -813.6f; myY = 179.4f; run(60); check(shows("Open your stash"), "the stash is at home"); tap('E'); run(5); check(menuOpen(), "it opens");
        while (menuOpen()) tap(VK_BACK);
        dead = true; run(5); dead = false; run(60); check(entities.empty(), "dying clears the bag prop");
        tap(VK_F5); enter(mainPage(), "Turn everything off"); while (menuOpen()) tap(VK_BACK); run(30);
        check(entities.empty() && blipsMade.empty(), "off leaves nothing");
        check(shown == hides && hides > 0, "hidden props come back when it stops");
        tap(VK_F5); enter(enter(mainPage(), "GTA 6 mode"), "GTA 6 mode"); if (ini["Six"] != "1") tap(VK_RETURN); while (menuOpen()) tap(VK_BACK);
        ini["ModLootBag"] = "0"; myX = 10; myY = 20; myZ = 30; things = 101;
        { Page &p = into("Loot and bags"); if (ini["ModLootGrab"] != "1") { to(p, "Grab things"); tap(VK_RETURN); } while (menuOpen()) tap(VK_BACK); }
        run(80); tap('E'); run(5);
        things = 0; run(4200); const std::string full = ini["ModLootBag"]; dead = true; run(5); dead = false; run(5);
        check(full != std::string(25, '0') && ini["ModLootBag"] != full, "dying loses some of the bag");
