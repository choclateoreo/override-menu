    } else if (mode == "partner") {
        static int health = 500, wanted = 0; static float spotX, spotY;
        fakes[id::GET_ENTITY_HEALTH] = [] { ret(health); };
        static float atX = 10, atY = 20;
        fakes[id::GET_ENTITY_COORDS] = [] { ret(vec(atX, atY, 30)); };
        fakes[id::ADD_BLIP_FOR_COORD] = [] { blipsMade.insert(++nextEntity); spotX = f(0); spotY = f(1); ret(nextEntity); };
        fakes[id::GET_PLAYER_WANTED_LEVEL] = [] { ret(wanted); };
        tap(VK_F5); Page &six = enter(mainPage(), "GTA 6 mode"); enter(six, "GTA 6 mode"); Page &p = into("Partner");
        const auto press = [&](const char *row) { to(p, row); tap(VK_RETURN); run(60); };
        const auto close = [] { while (menuOpen()) tap(VK_BACK); };
        press("Wait or follow"); check(lastToast.find("first") != std::string::npos && entities.empty(), "orders need a partner");
        press("Call your partner"); check(!entities.empty() && blipsMade.size() == 1, "partner is made, with a blip");
        run(2500); check(lastToast.find("Nova: ") == 0, "they arrive and say something");
        press("Wait or follow"); check(lastToast.find("waiting") != std::string::npos, "they wait");
        press("Wait or follow"); check(lastToast.find("with you") != std::string::npos, "they follow");
        close(); health = 110; run(60); check(lastToast.find("is down") != std::string::npos, "they go down");
        tap('E', 4); health = 500; run(30); check(lastToast.find("back on") != std::string::npos && ini["ModPartnerTrust"] == "2", "helping them up builds trust");
        run(7600); check(std::atoi(ini["ModPartnerTrust"].c_str()) > 2, "time together builds trust");
        tap(VK_F5); into("Partner");
        press("Send them home"); check(entities.empty() && blipsMade.empty(), "sent home, nothing left");
        press("Call your partner"); run(2500); missionOn = true; run(30); missionOn = false; check(entities.empty() && blipsMade.empty(), "a mission clears it");
        press("Call your partner"); run(2500); dead = true; run(30); dead = false; check(entities.empty() && blipsMade.empty(), "dying clears it");
        press("Call your partner"); run(2500); close(); tap(VK_F5); to(mainPage(), "Turn everything off"); tap(VK_RETURN); run(60);
        check(entities.empty() && blipsMade.empty(), "Turn everything off clears it");

        frameMs = 16; missionOn = false; dead = false;
        close(); tap(VK_F5); enter(enter(mainPage(), "GTA 6 mode"), "GTA 6 mode"); close();
        tap(VK_F5); Page &q = into("Partner");
        const auto go_ = [&](const char *row) { to(q, row); tap(VK_RETURN); run(60); };
        go_("Call your partner"); run(2500);
        { const int before = std::atoi(ini["ModPartnerTrust"].c_str()), cash = cash_;
          go_("Job for two"); check(blipsMade.size() == 2, "a job for two has a pink blip");
          close(); atX = spotX; atY = spotY; run(60); tap('E', 4); run(60);
          check(blipsMade.size() == 2 && lastToast.find("carry") != std::string::npos, "the bag is picked up, on to the drop off");
          atX = spotX; atY = spotY; run(60);
          check(cash_ > cash && std::atoi(ini["ModPartnerTrust"].c_str()) > before && blipsMade.size() == 1 && entities.size() == 1, "the job pays, builds trust and cleans up");
          check(ini["ModPartnerMemory"] == "1", "they remember the job"); }
        { wanted = 2; run(60); wanted = 0; lastToast.clear(); run(60); check(ini["ModPartnerMemory"] == "2", "escaping the police is remembered"); }
        tap(VK_F5); into("Partner"); enter(q, "Trust"); run(5); check(shows("Daily cut") && shows("of 100"), "trust page shows levels");
        tap(VK_BACK); go_("Send them home"); close(); run(1700);      // a witness from before is off the map by then
        check(entities.empty() && blipsMade.empty(), "home again");
        frameMs = 1000; lastToast.clear();
        for (int i = 0; i < 900 && blipsMade.empty(); ++i) run(1);
        frameMs = 16; run(5);
        check(blipsMade.size() == 1 && lastToast.find("Found something for us") != std::string::npos, "a text when apart, with a blip");
        atX = spotX; atY = spotY; run(120); tap('E', 4); run(60);
        printf("after find: %zu things %zu blips, %s\n", entities.size(), blipsMade.size(), lastToast.c_str());
        tap(VK_F5); to(mainPage(), "Turn everything off"); tap(VK_RETURN); run(60);
        check(entities.empty() && blipsMade.empty(), "off clears a find too");
