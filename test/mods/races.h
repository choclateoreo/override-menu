    } else if (mode == "races") {
        static std::map<int, Vec3> at; static int tasked;
        fakes[id::GET_ENTITY_COORDS] = [] { const int e = static_cast<int>(args[0]); ret(e == 1 || e == inCar ? vec(myX, myY, myZ) : at.count(e) ? at[e] : vec(10, 20, 30)); };
        fakes[id::SET_PED_INTO_VEHICLE] = [] { if (args[0] == 1) inCar = static_cast<int>(args[1]); };
        fakes[id::IS_VEHICLE_DRIVEABLE] = [] { ret(1); };
        fakes[id::TASK_VEHICLE_DRIVE_TO_COORD] = [] { ++tasked; };
        static std::vector<Vec3> marks;                              // the next checkpoint is the widest marker
        fakes[id::DRAW_MARKER] = [] { if (f(10) > 10) marks.push_back(vec(f(1), f(2), f(3) + 1)); };
        const auto goTo = [](Vec3 p) { myX = p.x; myY = p.y; myZ = p.z; };
        const auto drive = [&] { for (int i = 0; i < 40 && !blipsMade.empty(); ++i) { marks.clear(); run(2); if (marks.empty()) break; goTo(marks.back()); run(3); } };
        tap(VK_F5); Page &p = enter(enter(mainPage(), "Jobs and games"), "Street races");
        const auto start = [&](const char *row) { home(); Page &q = enter(enter(mainPage(), "Jobs and games"), "Street races"); to(q, row); tap(VK_RETURN); while (menuOpen()) tap(VK_BACK); };
        pick(p, "Your bet", 1); pick(p, "Other drivers", 2);
        inCar = 200; start("Start a race");
        check(entities.size() == 6 && !blipsMade.empty(), "three drivers and their cars line up");
        check(tasked == 0, "they wait for the countdown");
        run(220); check(tasked >= 3, "then they drive"); check(shows("of 4") && shows("Checkpoint 1 of 9"), "place and checkpoint show");
        int before = cash_; drive();
        check(cash_ > before, "winning pays"); check(entities.empty() && blipsMade.empty(), "and cleans up");
        start("Start a race"); run(220); before = cash_; keys['G'] = true; run(3); keys['G'] = false; run(2);
        check(cash_ == before - 500 && entities.empty() && blipsMade.empty(), "giving up loses the bet");
        inCar = 200; start("Time trial"); run(220); check(entities.empty(), "a time trial is just you"); drive();
        check(!ini["ModRacesPace1"].empty(), "a best time is saved");
        inCar = 200; start("Drag race"); run(220); check(entities.size() == 2, "drag has one driver"); drive(); check(blipsMade.empty() && entities.empty(), "drag ends");
        inCar = 200; stars = 0; start("Police chase race"); run(220); check(stars == 2, "the chase starts with two stars"); start("Quit the race"); check(stars == 0 && entities.empty(), "stopping drops them");
        inCar = 0; start("Start a race"); check(inCar >= 1000 && entities.size() == 7, "on foot you get a car");
        missionOn = true; run(3); missionOn = false; check(blipsMade.empty() && entities.size() <= 1, "a mission stops it");
        entities.clear(); inCar = 200; start("Start a race"); dead = true; run(3); dead = false; check(entities.empty() && blipsMade.empty(), "so does dying");
        start("Start a race"); home(); to(mainPage(), "Turn everything off"); tap(VK_RETURN); run(10); check(entities.empty() && blipsMade.empty(), "and Turn everything off");
