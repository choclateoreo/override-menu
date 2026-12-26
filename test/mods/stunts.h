    } else if (mode == "stunts") {
        static bool air; static Vec3 side = vec(10, 15, 0); static int noCol, lights, nitrous, forces, smokeOn;
        static float pace = 30;
        fakes[id::GET_PED_IN_VEHICLE_SEAT] = [] { ret(1); };
        fakes[id::GET_ENTITY_SPEED] = [] { ret(pace); };
        fakes[id::GET_ENTITY_SPEED_VECTOR] = [] { ret(side); };
        fakes[id::IS_VEHICLE_ON_ALL_WHEELS] = [] { ret(air ? 0 : 1); };
        fakes[id::IS_ENTITY_IN_AIR] = [] { ret(air ? 1 : 0); };
        fakes[id::SET_ENTITY_NO_COLLISION_ENTITY] = [] { ++noCol; };
        fakes[id::DRAW_LIGHT_WITH_RANGE] = [] { ++lights; };
        fakes[id::SET_NITROUS_IS_ACTIVE] = [] { nitrous = static_cast<int>(args[1]); };
        fakes[id::APPLY_FORCE_TO_ENTITY_CENTER_OF_MASS] = [] { ++forces; };
        fakes[id::TOGGLE_VEHICLE_MOD] = [] { smokeOn = static_cast<int>(args[2]); };
        inCar = 205; const float quiet = cost(100).second;      // in a car, like the end
        tap(VK_F5); check(menuOpen(), "menu opens");
        Page &cars = enter(mainPage(), "Cars");
        Page &p = enter(cars, "Stunts and drifting");
        for (const Item &i : p.items) check(!wide(i.hint.c_str()), "hint is short");
        Page &sc = enter(p, "Scores");
        for (const char *row : {"Drift score", "Stunt score", "Stunts pay"}) { to(sc, row); tap(VK_RETURN); }
        tap(VK_BACK);
        for (const char *row : {"Drift mode", "Drive on walls", "Neon lights", "Nitro", "Ghost traffic", "Tank car", "Super brakes", "Bouncy car", "Hydraulic hops"}) { to(p, row); tap(VK_RETURN); }
        pick(p, "Tire smoke", 1); tap(VK_F5);
        const int cash = cash_;
        run(400);
        check(lights > 0 && noCol > 0 && smokeOn == 1, "neon, ghost traffic and smoke work");
        tap('R'); check(nitrous == 1, "nitro fires once the tank has filled by drifting");
        run(200); check(nitrous == 0, "flames stop");
        side = vec(0, 20, 0); run(200);
        check(cash_ > cash && !ini["ModStuntsDrift"].empty(), "drift banks, pays and is saved");
        ini["ModStuntsStunt"] = "0"; air = true; run(100); air = false; run(3);
        check(std::atoi(ini["ModStuntsStunt"].c_str()) > 0, "a jump scores");
        ini["ModStuntsStunt"] = "0"; pace = 5; air = true; run(60); air = false; run(3); pace = 30;
        check(ini["ModStuntsStunt"] == "0", "a hop on the spot pays nothing");
        side = vec(10, 15, 0); run(100); hitNow = true; run(2); hitNow = false;
        check(lastToast.find("lost") != std::string::npos, "a crash loses the drift");
        inCar = 0; run(3); check(smokeOn == 0, "leaving the car restores smoke");
        forces = lights = 0; run(20); check(!forces && !lights, "nothing on foot");
        inCar = 205; run(5); check(smokeOn == 1, "back in the car");
        missionOn = true; run(3); check(smokeOn == 0, "a mission restores the car");
        lights = 0; run(10); check(!lights, "quiet in a mission");
        missionOn = false; dead = true; run(3); check(smokeOn == 0, "death restores the car"); dead = false; run(3);
        home(); to(mainPage(), "Turn everything off"); tap(VK_RETURN); tap(VK_F5);
        lights = forces = noCol = 0; run(20);
        check(!lights && !forces && !noCol && smokeOn == 0, "everything off stops it");
        check(cost(100).second <= quiet + 1, "idle adds nothing");
        check(entities.empty() && blipsMade.empty(), "nothing left behind");
