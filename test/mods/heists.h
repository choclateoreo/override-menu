    } else if (mode == "heists") {
        tap(VK_F5); check(menuOpen(), "menu opens");
        Page &p = enter(enter(mainPage(), "Jobs and games"), "Heists");
        const auto clean = [] { return entities.empty() && blipsMade.empty(); };
        // turn the dial until it goes pink, then hold still
        const auto crack = [] {
            const auto in = [] { return std::any_of(lastDrawn.begin(), lastDrawn.end(), [](const std::string &l) { return l[0] == 'R' && l.find("\t0.015000\t255\t92\t158\t255") != std::string::npos; }); };
            for (int i = 0; i < 400 && !in(); ++i) { stickX = 0.03f; run(1); }
            stickX = 0; run(150);
        };
        const auto stand = [](float x, float y, float z) { myX = x; myY = y; myZ = z; };
        const auto start = [&](const char *row) { to(p, row); tap(VK_RETURN); run(20); tap(VK_F5); run(5); };
        const auto reopen = [&] { menuShow(p); run(3); };

        pick(p, "Difficulty", 1); pick(p, "Crew", 2);
        pick(p, "Rob a bank", 0); run(20); tap(VK_F5); run(5);
        check(shows("Get in") && shows("Time ") && entities.size() == 2 && !blipsMade.empty(), "bank job starts with a crew of two");
        stand(147, -1045, 29.4f); run(10); check(shows("Drill the vault") && entities.size() == 3, "a guard and the drill prompt at the branch");
        tap('E'); run(3); crack(); check(shows("Grab the cash") && stars == 3, "drilled, police called");
        run(1000); check(shows("Bag $") && stars == 4, "the bag fills and the heat rises");
        stand(200, -1045, 29.4f); run(5); check(shows("Lose the police"), "leaving starts the getaway");
        stand(-14, -1442, 31); run(100); check(cash_ == 5000, "no pay while wanted");
        stars = 0; run(700); check(cash_ > 10000 && clean() && std::atoi(ini["ModHeistsEarned"].c_str()) == cash_ - 5000, "laid low, paid, all cleaned up");

        fakes[id::SET_PED_INTO_VEHICLE] = [] {};   // seating a guard must not seat you
        reopen(); carSpeed = 10; stand(500, 500, 30); start("Armored truck");
        check(entities.size() == 5 && inCar == 0, "truck, two guards and crew");
        stand(10, 20, 30); run(5); check(shows("Stop the truck first."), "a moving truck can't be opened");
        carSpeed = 0; run(5); check(shows("Drill the doors") && shows("Blow the doors"), "stopped: drill or blow");
        { const int had = explosions; tap('R'); run(60); check(explosions == had + 1 && shows("Bag $"), "blown open, grabbing"); }
        { const int had = cash_; dead = true; run(5); check(clean() && cash_ == had && lastToast == "You lost the bag.", "dying loses the bag"); dead = false; run(5); }

        stars = 0; reopen(); stand(147, -1035, 29); start("Crack an ATM"); stand(147.6f, -1035.8f, 29.3f); run(10); tap('E'); run(3); crack(); run(700);
        check(shows("Lose the police"), "a full bag starts the getaway");
        fakes[id::IS_PLAYER_BEING_ARRESTED] = [] { ret(1); }; run(5); fakes.erase(id::IS_PLAYER_BEING_ARRESTED);
        check(clean() && lastToast == "Busted. The bag is gone.", "busted loses the bag");

        stars = 0; reopen(); stand(0, 0, 30); start("Warehouse raid"); stand(133, -3092, 5.9f); run(10);
        check(entities.size() == 6, "warehouse guards");
        tap('G'); run(5); check(clean(), "quit from the prompt");
        reopen(); stand(0, 0, 30); start("Jewelry van"); stand(-633, -245, 38); run(30); check(entities.size() == 7, "van and its guards");
        missionOn = true; run(5); check(clean(), "a mission ends it"); missionOn = false; run(5);
        reopen(); stand(0, 0, 30); start("Warehouse raid"); home(); run(3); enter(mainPage(), "Turn everything off"); run(10); check(clean(), "Turn everything off clears it");
