    } else if (mode == "storms") {
        static float px, py, pz, tint; fakes[id::SET_TIMECYCLE_MODIFIER_STRENGTH] = [] { tint = f(0); }; static int shoves, grips, windSet; static float lastGrip, lastWind, rain;
        fakes[id::SET_ENTITY_COORDS_NO_OFFSET] = [] { px = f(1); py = f(2); pz = f(3); };     // storm props, not the player
        fakes[id::APPLY_FORCE_TO_ENTITY_CENTER_OF_MASS] = [] { ++shoves; };
        fakes[id::SET_OVERRIDE_TRACTION_LOSS_MULTIPLIER] = [] { ++grips; lastGrip = f(1); };
        fakes[id::SET_WIND_SPEED] = [] { ++windSet; lastWind = f(0); };
        fakes[id::GET_RAIN_LEVEL] = [] { ret(rain); };
        tap(VK_F5); check(menuOpen(), "menu opens");
        Page &world = enter(mainPage(), "World");
        Page &p = enter(world, "Storms");

        to(p, "Hurricane"); tap(VK_RETURN); run(30);
        check(shows("Hurricane, breeze"), "hurricane starts as a breeze");
        check(lastWind > 0 && lastWind < 3, "light wind first");
        clockMs += 31000; run(3); clockMs += 31000; run(3); clockMs += 31000; run(40);
        check(shows("full storm"), "builds to a full storm");
        check(shoves > 0, "gusts push cars and people");
        check(entities.size() == 4, "debris flies");
        const int before = explosions; clockMs += 9000; run(3);
        check(explosions > before, "lightning in the full storm");
        const int calm = shoves; clockMs += 52000; run(40);
        check(shows("the eye") && lastWind == 0, "the eye is calm");
        clockMs += 31000; run(20); check(shows("back side") && shoves > calm, "back side blows");
        clockMs += 51000; run(3); clockMs += 31000; run(5);
        check(entities.empty() && lastWind < 0 && !shows("Hurricane,"), "hurricane ends and cleans up");

        to(p, "Quit the storm"); tap(VK_RETURN); run(3); check(lastToast == "No storm is running.", "nothing to quit");
        pick(p, "Strength", 2); to(p, "Tornado"); tap(VK_RETURN); run(60);
        check(entities.size() == 12 && blipsMade.size() == 1, "tornado column and blip");
        check(shows("Tornado "), "tornado distance on screen");
        myX = px; myY = py; shoves = 0; const int was = cash_; clockMs += 1100; run(2); myX = px; myY = py; clockMs += 1100; run(30);
        check(shows("Chase pay"), "chasing earns");
        check(shoves > 0, "tornado pulls things");
        to(p, "Quit the storm"); tap(VK_RETURN); run(5);
        check(cash_ > was, "chase pay paid");
        check(entities.empty() && blipsMade.empty(), "tornado cleaned up");

        myX = 10; myY = 20;
        to(p, "Flood"); tap(VK_RETURN); inCar = 200; run(90);
        check(grips > 0 && lastGrip > 1, "flood roads are slippery");
        to(p, "Quit the storm"); tap(VK_RETURN); run(5);
        check(lastGrip == 1, "grip restored");

        to(p, "Thunderstorm"); tap(VK_RETURN); clockMs += 5000; const int bolts = explosions; run(10);
        check(explosions > bolts, "thunderstorm strikes");
        to(p, "Heat wave"); tap(VK_RETURN); run(20);
        check(shows("Heat wave") && tcIndex == 77, "heat wave haze");
        to(p, "Sandstorm"); tap(VK_RETURN); run(5);
        check(tcIndex == -1 && tint == 1, "haze cleared and strength put back");
        clockMs += 21000; run(20); check(entities.size() == 4, "sand debris");
        missionOn = true; run(5);
        check(entities.empty() && lastWind < 0, "a mission ends the storm");
        missionOn = false; run(5);

        to(p, "Tornado"); tap(VK_RETURN); run(40); dead = true; run(5);
        check(entities.empty() && blipsMade.empty(), "death ends the storm");
        dead = false; run(5);

        rain = 0.5f; grips = 0; to(p, "Slippery roads"); tap(VK_RETURN); run(90);
        check(grips > 0 && lastGrip > 1, "rain makes roads slippery");
        to(p, "Random storms"); tap(VK_RETURN); run(5); clockMs += 800000; run(20);
        check(shows("Weather alert"), "random storm warns");
        home(); Page &top = mainPage(); to(top, "Turn everything off"); tap(VK_RETURN); run(80);
        check(entities.empty() && blipsMade.empty() && lastGrip == 1 && lastWind < 0, "Turn everything off resets");
