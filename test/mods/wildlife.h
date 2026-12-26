    } else if (mode == "wildlife") {
        tap(VK_F5); check(menuOpen(), "menu opens");
        { Page &six = enter(mainPage(), "GTA 6 mode"); to(six, "GTA 6 mode"); tap(VK_RETURN); }
        const auto row = [](const char *name) { home(); Page &w = into("Wildlife"); to(w, name); tap(VK_RETURN); tap(VK_F5); run(5); };
        static const auto model = [](const char *m) { static const char *name; name = m; fakes[id::GET_ENTITY_MODEL] = [] { ret(static_cast<int>(args[0]) == 1 ? playerModel : joaat(name)); }; };
        run(1500); check(!entities.empty() && entities.size() <= 4, "animals turn up by default, no more than chosen");
        row("More animals"); check(entities.empty(), "and go when turned off");

        model("a_c_retriever"); row("More animals"); run(2500); lastToast.clear(); tap('E'); run(5); check(lastToast.find("follow") != std::string::npos, "a fed stray follows");
        run(40); tap('T'); run(40); check(ini["ModWildlifeDog"] == "0" && ini["ModWildlifeDogOut"] == "1", "and can be adopted");
        row("More animals"); run(40); check(entities.size() == 1, "your dog stays when the others go");
        row("Dog at your side"); run(40); check(entities.empty() && blipsMade.empty(), "and waits at home when turned off");
        row("Dog at your side"); run(1500); check(entities.size() == 1, "and comes back when called");
        { static float fx, fy; fx = fy = 0;
          fakes[id::TASK_GO_TO_COORD_ANY_MEANS] = [] { memcpy(&fx, &args[1], 4); memcpy(&fy, &args[2], 4); };
          for (int i = 0; i < 40 && !fx; ++i) run(500);
          check(fx != 0, "the dog smells something");
          const int had = cash_; const float x = myX, y = myY; myX = fx; myY = fy;
          fakes[id::GET_ENTITY_COORDS] = [] { ret(vec(myX, myY, myZ)); };
          run(10); tap('E'); run(5); check(cash_ > had, "digging there pays");
          fakes.erase(id::GET_ENTITY_COORDS); fakes.erase(id::TASK_GO_TO_COORD_ANY_MEANS); myX = x; myY = y; }
        row("Dog at your side");

        ini["ModWildlifePhotos"] = "0011111111111111"; model("a_c_deer"); row("Photo list"); run(40); tap('E'); run(5); check(ini["ModWildlifePhotos"].substr(0, 2) == "10", "a photo is saved");
        { const int had = cash_; model("a_c_boar"); run(40); tap('E'); run(5); check(cash_ == had + 25000 + 150, "the full list pays"); }
        model("a_c_deer");
        row("Photo list");

        fakes[id::GET_CLOSEST_VEHICLE_NODE_WITH_HEADING] = [] { *reinterpret_cast<Vec3 *>(args[3]) = vec(myX, myY, myZ); ret(1); };
        row("Hunting trip"); run(20); check(entities.size() == 5 && blipsMade.size() == 6, "the hunt stocks the area");
        { const int had = cash_; fakes[id::IS_PED_DEAD_OR_DYING] = [] { ret(1); }; fakes[id::GET_PED_SOURCE_OF_DEATH] = [] { ret(1); };
          run(40); check(cash_ == had + 5 * 900 + 1500, "patient kills and the bonus pay"); }
        check(blipsMade.empty(), "the hunt leaves no blips"); fakes.erase(id::IS_PED_DEAD_OR_DYING); entities.clear();

        row("Animal control"); run(20); check(entities.size() == 1, "one loose animal");
        { const int had = cash_; if (!entities.empty()) myX = 10.0f + *entities.begin() % 7; run(2); tap('E'); run(5); myX = 10; check(cash_ > had && entities.empty() && blipsMade.empty(), "catching it pays and cleans up"); }

        row("Feed the birds"); check(entities.size() == 3, "birds come");
        row("Hunting trip"); run(20); missionOn = true; run(5); check(entities.empty() && blipsMade.empty(), "a mission clears it all"); missionOn = false;
        row("Animal control"); run(20); dead = true; run(5); check(entities.empty() && blipsMade.empty(), "so does dying"); dead = false;

        fakes[id::IS_PED_SWIMMING] = [] { ret(1); }; model("a_c_sharktiger");
        run(60); check(blipsMade.size() == 1, "a shark is marked"); fakes.erase(id::IS_PED_SWIMMING); run(40); check(blipsMade.empty(), "and unmarked on land");

        row("More animals"); run(1500); row("Hunting trip"); run(20);
        home(); to(mainPage(), "Turn everything off"); tap(VK_RETURN); run(200); check(entities.empty() && blipsMade.empty(), "turn everything off clears it");
