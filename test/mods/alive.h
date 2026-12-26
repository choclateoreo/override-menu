    } else if (mode == "alive") {
        static int hour, day; hour = 8; day = 2;
        static float cars; static int sent, booms; static std::string sky;
        fakes[id::GET_CLOCK_HOURS] = [] { ret(hour); };
        fakes[id::GET_CLOCK_DAY_OF_WEEK] = [] { ret(day); };
        fakes[id::HAS_ANIM_SET_LOADED] = [] { ret(1); };
        fakes[id::GET_WATER_HEIGHT] = [] { *reinterpret_cast<float *>(args[3]) = 0; ret(1); };
        fakes[id::GET_SAFE_COORD_FOR_PED] = [] { *reinterpret_cast<Vec3 *>(args[4]) = vec(f(0), f(1), 30); ret(1); };
        fakes[id::SET_VEHICLE_DENSITY_MULTIPLIER_THIS_FRAME] = [] { cars = f(0); ++sent; };
        fakes[id::ADD_EXPLOSION] = [] { ++booms; };
        fakes[id::SET_WEATHER_TYPE_OVERTIME_PERSIST] = [] { sky = s(0); };
        fakes[id::CLEAR_WEATHER_TYPE_PERSIST] = [] { sky = ""; };
        tap(VK_F5); check(menuOpen(), "menu opens");
        Page &six = enter(mainPage(), "GTA 6 mode"); to(six, "GTA 6 mode"); tap(VK_RETURN); tap(VK_F5); run(5);
        const auto act = [](const char *row) { tap(VK_F5); Page &p = into("Living city"); to(p, row); tap(VK_RETURN); while (menuOpen()) tap(VK_BACK); run(5); };

        run(100); check(cars > 1.5f, "rush hour fills the roads");
        hour = 2; run(100); check(cars < 0.5f, "quiet at night");
        for (Item &i : worldPage().items) if (i.label == "Traffic") { *i.index = 2; run(5); sent = 0; cars = 0; run(100); check(cars != 0.35f, "the World page's traffic wins"); *i.index = 0; }

        hour = 8; run(8000); check(!entities.empty() && entities.size() <= 11, "the city does things by itself");
        myX = 9000; run(200); myX = 10; act("Planes and boats"); act("Sirens and joggers"); run(100); check(entities.empty(), "off removes it all");
        act("Send a plane"); check(entities.size() == 2, "a plane and its pilot");
        act("Send a boat"); check(entities.size() == 4, "a boat");
        myX = 9000; run(200); check(entities.empty(), "released when far"); myX = 10;
        act("Send a plane"); run(12000); check(entities.empty(), "a plane leaves after a while");
        act("Fireworks show"); run(3000); check(booms == 30, "thirty fireworks");
        booms = 0; hour = 21; day = 5; run(3000); check(booms == 18, "one show on Friday night");

        check(sky.empty(), "weather left alone by default");
        hour = 9; act("Changing weather"); run(100); check(sky == "EXTRASUNNY", "sunny morning");
        hour = 15; day = 3; run(100); check(sky == "RAIN", "afternoon shower");
        act("Changing weather"); run(5); check(sky.empty(), "weather handed back");
        act("City right now"); check(lastToast.find("Midday") != std::string::npos, "says what the hour is like");

        act("Changing weather"); run(100); act("Send a plane"); missionOn = true; run(5); check(entities.empty() && sky.empty(), "mission clears all"); missionOn = false;
        run(100); act("Send a plane"); dead = true; run(5); check(entities.empty(), "death clears all"); dead = false; run(100);
        act("Send a boat"); home(); to(mainPage(), "Turn everything off"); tap(VK_RETURN); run(100);
        check(entities.empty() && sky.empty(), "turn everything off");
