    } else if (mode == "jobs") {
        static float bx, by; static bool aboard;
        fakes[id::ADD_BLIP_FOR_COORD] = [] { bx = f(0); by = f(1); blipsMade.insert(++nextEntity); ret(nextEntity); };
        fakes[id::IS_PED_IN_VEHICLE] = [] { ret(aboard ? 1 : 0); };
        fakes[id::GET_VEHICLE_BODY_HEALTH] = [] { ret(500.0f); };
        const auto drive = [] { myX = bx; myY = by; mySpeed = carSpeed = 0; run(80); };
        tap(VK_F5); check(menuOpen(), "menu opens");
        Page &p = enter(enter(mainPage(), "Jobs and games"), "Jobs");
        const auto start = [&p](const char *row) { home(); Page &j = enter(enter(mainPage(), "Jobs and games"), "Jobs"); to(j, row); tap(VK_RETURN); tap(VK_F5); run(5); };
        for (const Item &i : p.items) if (i.hint.size() >= 60) check(false, "hint too long");

        cash_ = 1000; start("Pizza delivery");
        check(inCar && !blipsMade.empty(), "pizza: a bike and a blip");
        drive(); check(cash_ > 1000, "pizza: paid at the door");
        const int first = cash_ - 1000; drive(); check(cash_ - 1000 > first * 2 - 200 && ini["ModJobsBest"] == "2", "pizza: keeps going with a streak");
        keys['G'] = true; run(3); keys['G'] = false; run(3);
        check(blipsMade.empty(), "G quits and removes the blip");

        inCar = 0; cash_ = 1000; aboard = false; fakes[id::GET_VEHICLE_MAX_NUMBER_OF_PASSENGERS] = [] { ret(3); };
        start("Taxi"); myX = bx; myY = by; run(100);
        check(entities.size() == 2, "taxi: a cab and a rider");
        // the pretend ped stands near (10..16, 20)
        fakes[id::GET_ENTITY_COORDS] = [] { ret(vec(myX, myY, 30)); };
        carSpeed = 0; run(20); aboard = true; run(20); drive();
        check(cash_ > 1000, "taxi: paid on arrival");
        aboard = false; start("Quit the job");
        check(blipsMade.empty() && entities.size() <= 1, "quit cleans up (the car you sit in stays)");

        inCar = 0; cash_ = 1000; start("Car delivery"); drive();
        check(!entities.empty(), "delivery: the car appears");
        inCar = *entities.rbegin(); run(5); drive();
        check(cash_ > 1000 && cash_ < 2000, "delivery: paid, less for damage");
        start("Quit the job"); inCar = 0;

        for (const char *row : {"Paramedic", "Courier run", "Rubbish round"}) {
            start(row); myX = bx; myY = by; run(100); check(!blipsMade.empty(), row);
            missionOn = true; run(3); check(blipsMade.empty(), "a mission stops it"); inCar = 0; run(3);
            check(entities.empty(), "and removes everything"); missionOn = false;
        }
        start("Courier run"); run(8000); check(lastToast.find("Too slow") != std::string::npos, "running out of time ends the streak");
        dead = true; run(3); check(blipsMade.empty(), "dying stops it"); dead = false;
        start("Pizza delivery"); home(); to(mainPage(), "Turn everything off"); tap(VK_RETURN); run(10);
        inCar = 0; check(blipsMade.empty(), "turn everything off stops it");
