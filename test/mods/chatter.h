    } else if (mode == "chatter") {
        static int roll = 0;
        fakes[id::GET_RANDOM_INT_IN_RANGE] = [] { ret(std::min(roll, static_cast<int>(args[1]) - 1)); };
        tap(VK_F5); check(menuOpen(), "menu opens");
        Page &six = enter(mainPage(), "GTA 6 mode"); to(six, "GTA 6 mode"); if (!sixIsOn()) tap(VK_RETURN);
        for (const Item &i : chatterMod.page().items) if (i.hint.size() >= 60) check(false, i.hint.c_str());
        home(); tap(VK_F5); check(!menuOpen(), "menu closed");
        const auto tapKey = [](int k) { run(20); keys[k] = true; run(3); keys[k] = false; run(3); };
        // the pretend people stand around x 10..16, y 20; look at them from 5 m
        myX = 5; myY = 20; camYaw = -90; mySpeed = 0; cash_ = 1000; roll = 0;
        run(200); check(shows("Flip them off") && shows("Compliment"), "prompts for someone a few steps away"); run(500); check(!shows("Flip them off"), "and they go away again if you ignore them");
        said.clear(); fightsWithMe = 0; myX = 90; run(40); myX = 5; run(120); tapKey('R'); check(said["GENERIC_INSULT_HIGH"] && fightsWithMe, "flipping off gets a fight");
        run(400); tapKey('T'); check(lastToast == "They liked that.", "a compliment lands");
        fakes[id::IS_PED_STILL] = [] { ret(1); }; fights.clear();
        lastToast.clear(); run(330); check(lastToast.find("supercar") != std::string::npos, "two people talking are overheard without a button");
        run(700); check(!blipsMade.empty(), "and the end of it is a tip on the map");
        missionOn = true; run(5); check(entities.empty() && blipsMade.empty(), "a mission clears the tip"); missionOn = false;
        run(1400); check(lastToast.find('"') == 0, "the next talk is another one");
        fakes.erase(id::IS_PED_STILL);
        home(); into("Street talk"); to(chatterMod.page(), "Drop the tip"); tap(VK_RETURN); home(); tap(VK_F5);
        // somebody turns up: with a grudge after all that
        camYaw = 90; myX = 60; stars = 0; fightsWithMe = 0; lastToast.clear(); roll = 1;      // dice(3) != 0: a street character
        run(34000); check(!entities.empty(), "someone comes into your day");
        missionOn = true; run(5); check(entities.empty() && blipsMade.empty(), "a mission sends them off"); missionOn = false;
        roll = 0; run(14000); check(!entities.empty() || !lastToast.empty(), "and a grudge or a warning turns up later");
        home(); into("Street talk"); to(chatterMod.page(), "Who remembers you"); tap(VK_RETURN); check(lastToast.find("Friends ") == 0 && lastToast.find("Grudges 0") == std::string::npos, "friends and grudges are counted"); home(); tap(VK_F5);
        camYaw = -90; myX = 5;
        home(); to(mainPage(), "Turn everything off"); tap(VK_RETURN); run(10);
        check(entities.empty() && blipsMade.empty(), "turn everything off leaves nothing behind");
        six.sel = 0; home(); Page &again = enter(mainPage(), "GTA 6 mode"); to(again, "GTA 6 mode"); if (!sixIsOn()) tap(VK_RETURN); home(); tap(VK_F5);
        static int driver = 0;
        fakes[id::IS_PED_IN_ANY_VEHICLE] = [] { ret((static_cast<int>(args[0]) == 1 ? inCar != 0 : driver != 0) ? 1 : 0); };
        fakes[id::GET_VEHICLE_PED_IS_IN] = [] { ret(static_cast<int>(args[0]) == 1 ? inCar : 201); };
        fakes[id::GET_PED_IN_VEHICLE_SEAT] = [] { ret(driver); };
        myX = 8; driver = 105; inCar = 200; carSpeed = mySpeed = 0; roll = 0; run(400); check(shows("Flip off the driver") && shows("Yell at them"), "from the car, at the driver next to you");
        tapKey('T'); run(150); check(shows("Race them") && shows("Yell again"), "they yell back and you choose");
        const int before = cash_; tapKey('E'); check(activityOn(), "a race starts");
        run(20); tapKey('G'); check(!activityOn() && blipsMade.empty(), "and you can quit it");
        roll = 1; run(400); tapKey('R'); run(150); tapKey('R'); check(lastToast == "They've had enough and drive off.", "or yell until they leave");
        run(400); tapKey('T'); run(150); tapKey('E'); myX = 10; run(20); check(cash_ >= before && blipsMade.size() <= 1, "a race can end");
        home(); to(mainPage(), "Turn everything off"); tap(VK_RETURN); run(10); check(entities.empty() && blipsMade.empty(), "off again, nothing left");
