    } else if (mode == "streetlife") {
        tap(VK_F5); check(menuOpen(), "menu opens");
        Page &six = enter(mainPage(), "GTA 6 mode"); to(six, "GTA 6 mode"); tap(VK_RETURN);
        Page &life = into("Street life");
        // The pretend game seats you whenever anyone is put in a car; only do that when it's you.
        fakes[id::SET_PED_INTO_VEHICLE] = [] { if (static_cast<int>(args[0]) == 1) inCar = static_cast<int>(args[1]); };
        const auto shut = [] { while (menuOpen()) tap(VK_BACK); };
        const auto openIt = [&] { shut(); tap(VK_F5); into("Street life"); };
        const auto begin = [&](int i) { openIt(); pick(life, "Start one now", i); run(200); shut(); run(5); };
        const auto end = [&] { openIt(); to(life, "End this scene"); tap(VK_RETURN); run(3); shut(); };
        shut();
        for (int i = 0; i < 16; ++i) {
            begin(i);
            const bool up = !entities.empty() && entities.size() <= 12 && blipsMade.size() == 1;
            if (!up) printf("     scene %d: %d things, %d blips, %s\n", i, (int)entities.size(), (int)blipsMade.size(), lastToast.c_str());
            check(up, "a scene appears with its blip"); run(100);
            end(); check(entities.empty() && blipsMade.empty(), "and ends cleanly");
        }
        int had = cash_; begin(7); tap('E'); run(3); check(cash_ == had - 20, "tipping the busker costs $20"); end();
        had = cash_; begin(8); tap('E'); run(600); check(cash_ >= had + 200 && entities.empty(), "fixing the car pays and ends");
        fakes[id::IS_PED_RAGDOLL] = [] { ret(1); };
        fakes[id::GET_ENTITY_COORDS] = [] { ret(vec(myX, myY, myZ)); };      // you're standing over them
        had = cash_; begin(2); tap('E'); run(5); tap('E'); run(5); check(cash_ >= had + 300 && entities.empty(), "returning the bag pays");
        had = cash_; begin(14); tap('E'); run(5); check(cash_ >= had + 300 && entities.empty(), "the person you helped pays you back");
        fakes.erase(id::IS_PED_RAGDOLL); fakes.erase(id::GET_ENTITY_COORDS);
        begin(1); run(3200); check(entities.empty() && blipsMade.empty(), "the takeover ends when police arrive");
        begin(6); missionOn = true; run(5); check(entities.empty() && blipsMade.empty(), "a mission clears it"); missionOn = false;
        begin(0); dead = true; run(5); check(entities.empty() && blipsMade.empty(), "dying clears it"); dead = false;
        begin(3); stars = 3; run(60); check(entities.empty(), "a chase ends it");      // under 3 stars needs a witness in GTA 6 mode
        begin(4); check(entities.empty(), "and none starts during one"); stars = 0;
        acts.clear(); run(30000); check(!entities.empty() || acts.size(), "one turns up by itself");
        begin(0); tap(VK_F5); enter(mainPage(), "Turn everything off"); run(10); shut(); check(entities.empty() && blipsMade.empty(), "turn everything off clears it");
        run(30000); check(entities.empty(), "and it stays off");
