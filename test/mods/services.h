    } else if (mode == "services") {
        tap(VK_F5); check(menuOpen(), "menu opens");
        fakes[id::GET_ENTITY_COORDS] = [] { ret(static_cast<int>(args[0]) == 1 ? vec(myX, myY, myZ) : vec(myX + 3, myY, myZ)); };
        fakes[id::IS_ENTITY_DEAD] = [] { ret(0); };
        fakes[id::IS_VEHICLE_SEAT_FREE] = [] { ret(1); };
        Page &s = sixPage(); menuShow(s); run(2); to(s, "GTA 6 mode"); tap(VK_RETURN); run(5);
        Page &p = servicesMod.page();
        const auto call = [&](const char *row) { menuShow(p); run(2); to(p, row); tap(VK_RETURN); home(); run(60); };
        cash_ = 5000; call("Food delivery"); check(cash_ == 4940, "food charged once");
        run(1200); check(entities.empty() && blipsMade.empty(), "food leaves and cleans up");
        cash_ = 0; call("Medic visit"); check(entities.empty() && cash_ == 0, "no money, no call"); cash_ = 9000;
        for (const char *row : {"Taxi ride", "Mechanic", "Weapon dealer", "Bodyguard", "Getaway driver", "Medic visit", "Tow truck", "Limo tour", "Clean-up crew"}) {
            call(row); run(20);
            menuShow(p); run(2); to(p, "Quit the call"); tap(VK_RETURN); tap(VK_RETURN); home(); run(5);
            check(entities.empty() && blipsMade.empty(), row);
        }
        fakes[id::GET_ENTITY_COORDS] = [] { ret(static_cast<int>(args[0]) == 1 ? vec(myX, myY, myZ) : vec(myX + 300, myY, myZ)); };
        cash_ = 5000; call("Taxi ride"); check(cash_ == 4850 && !entities.empty() && !blipsMade.empty(), "taxi drives over");
        run(6200); check(cash_ == 5000 && entities.empty() && blipsMade.empty(), "refund when they can't reach you");
        call("Taxi ride"); servicesMod.stop(); servicesMod.stop(); check(entities.empty() && blipsMade.empty(), "stop clears it");
        call("Taxi ride"); missionOn = true; run(10); check(entities.empty() && blipsMade.empty(), "mission clears it");
        missionOn = false; run(10);
        fakes[id::GET_ENTITY_COORDS] = [] { ret(static_cast<int>(args[0]) == 1 ? vec(myX, myY, myZ) : vec(myX + 3, myY, myZ)); };
        cash_ = 9000; call("Bodyguard"); run(1200); check(entities.size() == 1 && blipsMade.size() == 1, "bodyguard stays after the car leaves");
        call("Taxi ride"); check(shows("") && !entities.empty(), "a call works beside the guard");
        servicesMod.stop(); check(entities.empty() && blipsMade.empty(), "stop sends both home");
        fakes[id::DOES_BLIP_EXIST] = [] { ret(1); };
        cash_ = 5000; call("Taxi ride"); inCar = nextEntity - 2; 
        for (int e : entities) if (e < inCar) inCar = e;
        run(1500); check(cash_ == 4850, "taxi ride charges the fare once");
        inCar = 0; run(1200); check(entities.empty() && blipsMade.empty(), "taxi leaves after the ride");
        fakes[id::GET_PLAYER_WANTED_LEVEL] = [] { ret(2); };
        cash_ = 5000; call("Lawyer"); run(1200); check(cash_ == 3000 && entities.empty(), "lawyer charges by the star and leaves");
        call("Lawyer"); check(cash_ == 3000, "lawyer has a cooldown");
