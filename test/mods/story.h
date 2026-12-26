    } else if (mode == "story") {
        // Where every made thing stands, what was last marked, and who attacks.
        static std::map<int, Vec3> where; static std::set<int> foes; static Vec3 goal, drive; static int lastCar, driven;
        fakes[id::ADD_BLIP_FOR_COORD] = [] { goal = vec(f(0), f(1), f(2)); blipsMade.insert(++nextEntity); ret(nextEntity); };
        fakes[id::CREATE_VEHICLE] = [] { entities.insert(++nextEntity); lastCar = nextEntity; where[lastCar] = vec(myX, myY + 30, myZ); ret(nextEntity); };
        fakes[id::TASK_VEHICLE_DRIVE_TO_COORD_LONGRANGE] = [] { driven = static_cast<int>(args[1]); drive = vec(f(2), f(3), f(4)); };
        fakes[id::GET_ENTITY_COORDS] = [] { const int e = static_cast<int>(args[0]); ret(e == 1 ? vec(myX, myY, myZ) : where.count(e) ? where[e] : vec(10, 20, 30)); };
        fakes[id::TASK_COMBAT_PED] = [] { foes.insert(static_cast<int>(args[0])); };
        fakes[id::IS_PED_DEAD_OR_DYING] = [] { ret(foes.count(static_cast<int>(args[0])) ? 1 : 0); };
        const auto put = [](Vec3 v) { myX = v.x; myY = v.y; myZ = v.z; };
        const auto shut = [] { while (menuOpen()) tap(VK_BACK); };
        tap(VK_F5); enter(enter(mainPage(), "GTA 6 mode"), "GTA 6 mode"); shut();
        const auto open = []() -> Page & { while (menuOpen()) tap(VK_BACK); tap(VK_F5); return into("Missions"); };
        const auto progress = [] { std::string d = ini["ModStoryDone"]; d.resize(8, '0'); return d; };
        const auto play = [&](int chapter, bool quiet, bool die) {
            const std::string before = progress();
            std::set<std::string> diedAt; bool passed = false; int frames_ = 0;
            for (; frames_ < 3000; ++frames_) {
                if (shows("Mission passed")) { passed = true; break; }
                std::string now;
                for (const char *t : {"Follow the grey", "Stop the van", "Get in", "Bring", "Lose the police", "Outrun", "Scare", "Take out", "Clear out", "Keep Nico", "Take the", "Take their", "Grab the case", "Haggle or", "Go in loud or", "Stay", "Wait for", "Find Nico", "Get to", "Get the ledger"}) if (shows(t)) { now = t; break; }
                if (die && !now.empty() && !diedAt.count(now)) {
                    diedAt.insert(now);
                    dead = true; run(5);
                    check(entities.empty() && blipsMade.empty(), ("dying cleans up at " + now).c_str());
                    dead = false; run(5);
                    check(shows("Retry the mission"), "retry is offered");
                    inCar = 0; tap('E'); run(3);
                    continue;
                }
                if (now == "Follow the grey") { where[driven] = drive; put(vec(drive.x + 40, drive.y, drive.z)); }
                else if (now == "Stop the van") { inCar = 0; put(where[driven]); run(400); }
                else if (now == "Get in") inCar = lastCar;
                else if (now == "Bring") { inCar = lastCar; put(goal); }
                else if (now == "Lose the police" || now == "Outrun") stars = 0;
                else if (!now.empty()) {
                    inCar = 0; put(goal);
                    if (now == "Stay" || now == "Wait for") run(300);
                    else if (quiet && (now == "Haggle or" || now == "Go in loud or")) tap('R');
                    else tap('E');
                }
                run(20);
            }
            const std::string what = "chapter " + std::to_string(chapter + 1) + (die ? " with deaths" : "") + (quiet ? " the other way" : "");
            check(passed && progress()[chapter] != '0' && progress()[chapter] >= before[chapter], (what + " can be passed").c_str());
            if (!passed) { for (auto &l : lastDrawn) puts(l.c_str()); printf("toast %s\n", lastToast.c_str()); }
            run(5); check(entities.empty() && blipsMade.empty(), (what + " leaves nothing").c_str());
            run(500); inCar = 0; stars = 0;
        };
        for (int c = 0; c < 8; ++c) {
            const int cash = cash_;
            enter(open(), "Next mission"); shut();
            play(c, false, false);
            check(cash_ > cash + 4000, "it pays");
        }
        check(progress().find('0') == std::string::npos, "all eight saved in one string");
        for (int c = 0; c < 8; ++c) { pick(open(), "Replay a mission", c); shut(); play(c, c == 3 || c == 7, true); }
        enter(open(), "Next mission"); run(5); shut(); check(!activityOn(), "nothing starts once the story is done");
        pick(open(), "Replay a mission", 0); run(5); shut(); run(5); check(!blipsMade.empty(), "a mission is running");
        missionOn = true; run(5); check(entities.empty() && blipsMade.empty(), "a real mission stops it");
        missionOn = false; run(5); check(!shows("Retry the mission"), "and offers nothing");
        pick(open(), "Replay a mission", 1); run(5); shut(); enter(open(), "Quit the mission"); run(5); shut();
        check(!activityOn() && entities.empty() && blipsMade.empty(), "quit cleans up");
