    } else if (mode == "phone") {
        tap(VK_F5); check(menuOpen(), "menu opens");
        Page &six = enter(mainPage(), "GTA 6 mode"); enter(six, "GTA 6 mode");
        while (menuOpen()) tap(VK_BACK);
        run(40); keys['H'] = true; run(10); check(!shows("Settings"), "a short H does nothing");
        run(50); check(shows("Settings") && shows("Weather") && posed, "holding H takes the phone out");
        keys['H'] = false; run(20);
        check(blocked.count(27) && !blocked.count(30) && !blocked.count(31), "phone keys blocked, walking free");
        tap(VK_RETURN); check(shows("Police") && shows("Clear route"), "maps opens");
        tap(VK_DOWN); tap(VK_RETURN); check(blipsMade.size() == 1 && lastToast.find("Route set") != std::string::npos, "route to police");
        tap('G'); check(shows("Settings"), "G goes home"); tap(VK_RIGHT); tap('E'); check(shows("You have $"), "bank");
        cash_ += 300; run(250); check(shows("Came in $300"), "money that came in");
        tap('G'); tap('G'); run(30); check(!shows("Settings") && !posed && !blocked.count(27) && !blocked.count(172) && !blocked.count(38), "G puts it away, nothing stays blocked");
        keys['H'] = true; run(60); keys['H'] = false; run(2); tap(VK_F5); run(30); check(menuOpen() && !shows("Weather") && !posed, "the menu closes it");
        while (menuOpen()) tap(VK_BACK);
        menuShow(phoneMod.page()); run(2); to(phoneMod.page(), "Take out the phone"); tap(VK_RETURN); while (menuOpen()) tap(VK_BACK); run(40); check(shows("Settings"), "the row opens it"); padMode = true; run(5);
        padKeys[202] = true; run(3); padKeys[202] = false; run(30); check(!posed && !blocked.count(27) && !blocked.count(201), "B closes it"); padMode = false;
        keys['H'] = true; run(60); keys['H'] = false; missionOn = true; run(5); check(!posed && blipsMade.empty() && entities.empty(), "a mission clears it"); missionOn = false; run(40);
        check(!shows("Settings"), "and it stays away");
