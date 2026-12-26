    } else if (mode == "camera") {
        static int cams, rendering; static float camX, camFov;
        fakes[id::CREATE_CAM] = [] { ++cams; ret(7); };
        fakes[id::DESTROY_CAM] = [] { --cams; };
        fakes[id::RENDER_SCRIPT_CAMS] = [] { rendering = args[0] ? 1 : 0; };
        fakes[id::SET_CAM_COORD] = [] { camX = f(1); };
        fakes[id::SET_CAM_FOV] = [] { camFov = f(1); };
        fakes[id::SET_TIME_SCALE] = [] { timeScale = f(0); };
        fakes[id::GET_MISSION_FLAG] = [] { ret(missionOn ? 1 : 0); };
        tap(VK_F5); check(menuOpen(), "menu opens");
        Page &p = enter(mainPage(), "Camera");
        const auto clean = [] { return cams == 0 && rendering == 0 && timeScale == 1 && entities.empty() && blipsMade.empty(); };
        run(5); check(cams == 0, "idle makes no camera");
        for (int v = 1; v <= 10; ++v) { pick(p, "Camera view", v); run(10); check(cams == 1 && rendering == 1, "view uses one camera"); }
        pick(p, "Camera view", 0); run(3); check(clean(), "normal gives the camera back");
        pick(p, "Field of view", 4); run(3); check(cams == 1 && camFov == 90, "field of view applies");
        pick(p, "Field of view", 0); run(3); check(clean(), "auto drops it");
        inCar = 205; enter(p, "Movie mode"); run(900); check(cams == 1, "movie mode films the car");
        inCar = 0; run(3); check(clean(), "on foot movie mode rests"); enter(p, "Movie mode");

        enter(p, "Drone"); run(3); check(cams == 1 && rendering == 1, "drone flies");
        check(blocked.count(30) && blocked.count(31), "movement is blocked");
        while (menuOpen()) tap(VK_BACK);
        tap(VK_F5); check(menuOpen(), "menu opens while flying"); while (menuOpen()) tap(VK_BACK);
        stickY = -1; run(1000); stickY = 0; check(std::abs(camX - myX) <= 121, "drone stays within reach");
        tap('G'); run(3); check(clean() && !blocked.count(30), "G leaves the drone");

        tap(VK_F5); Page &q = enter(mainPage(), "Camera");
        enter(q, "Photo mode"); run(3); check(timeScale == 0, "photo freezes the world");
        while (menuOpen()) tap(VK_BACK);
        tap('G'); run(3); check(clean(), "G leaves photo mode");

        const auto photo = [] { tap(VK_F5); Page &c = enter(mainPage(), "Camera"); enter(c, "Photo mode"); run(3); };
        photo(); dead = true; run(3); check(clean(), "death gives the camera back"); dead = false; home();
        while (menuOpen()) tap(VK_BACK);
        photo(); missionOn = true; run(3); check(clean(), "mission gives the camera back"); missionOn = false;
        while (menuOpen()) tap(VK_BACK);
        photo(); padKeys[199] = true; run(3); padKeys[199] = false; run(3); check(clean(), "pause gives the camera back");
        while (menuOpen()) tap(VK_BACK);
        home(); run(2); { Page &c = enter(mainPage(), "Camera"); pick(c, "Camera view", 6); run(3); }
        padKeys[199] = true; run(3); check(clean(), "pause gives a view's camera back"); padKeys[199] = false;
        run(60); check(cams == 1 && rendering == 1, "the view comes back after the pause menu");
        while (menuOpen()) tap(VK_BACK);
        { tap(VK_F5); Page &c = enter(mainPage(), "Camera"); enter(c, "Black bars"); pick(c, "Camera view", 6); run(3); }
        home(); run(2); enter(mainPage(), "Turn everything off"); run(200); check(clean(), "Turn everything off cleans up");
