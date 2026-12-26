} else if (mode == "social") {
    static std::map<int, int> filming; static int cleared; static bool melee, air;
    fakes[id::TASK_START_SCENARIO_IN_PLACE] = [] { filming[static_cast<int>(args[0])] = 1; };
    fakes[id::CLEAR_PED_TASKS] = [] { ++cleared; filming.erase(static_cast<int>(args[0])); };
    fakes[id::IS_PED_IN_MELEE_COMBAT] = [] { ret(melee ? 1 : 0); };
    fakes[id::IS_ENTITY_IN_AIR] = [] { ret(air ? 1 : 0); };
    fakes[id::IS_PED_ON_FOOT] = [] { ret(1); };
    fakes[id::GET_PLAYER_WANTED_LEVEL] = [] { ret(stars); };
    tap(VK_F5); check(menuOpen(), "menu opens");
    Page &six = enter(mainPage(), "GTA 6 mode"); to(six, "GTA 6 mode"); tap(VK_RETURN); run(5);
    into("Social media"); home(); tap(VK_F5);
    const auto idle = cost(300); printf("COST with it on %.1f, most %d\n", idle.second, idle.first);
    check(filming.empty(), "nothing to film while you stand around");
    melee = true; run(40); melee = false; check(filming.size() == 4, "a fight gets exactly four phones out");
    run(900); check(filming.empty() && lastToast.find("Yapline @") == 0, "they are let go and a post appears");
    check(std::atoi(ini["ModSocialFollowers"].c_str()) > 0, "followers go up and are saved");
    cash_ = 1000; for (int i = 0; i < 12; ++i) { run(4500); melee = true; run(20); melee = false; run(900); }
    check(std::atoi(ini["ModSocialFollowers"].c_str()) >= 100 && cash_ > 1000, "a milestone pays");
    tap(VK_F5); Page &sp = into("Social media"); Page &r = enter(sp, "Recent posts");
    check(r.items.size() == 8 && r.items[0].tag.find("views") != std::string::npos, "keeps the last 8 posts");
    home();
    enter(into("Social media"), "Go live"); while (menuOpen()) tap(VK_BACK); run(20);
    check(shows("watching"), "the stream is on"); run(400); check(shows("Dare:"), "a dare appears");
    static Vec3 slide; slide = {}; fakes[id::GET_ENTITY_SPEED_VECTOR] = [] { ret(slide); };
    { const int had = cash_; inCar = 200; carSpeed = 50;
      for (int i = 0; i < 40 && cash_ < had + 500; ++i) { air = shows("jump a car"); slide.x = shows("drift a car") ? 10.0f : 0.0f; stars = shows("2 stars") ? 2 : 0; run(60); stars = 0; air = false; run(60); }
      check(cash_ >= had + 500, "a dare pays"); slide.x = 0; inCar = 0; carSpeed = 10; }
    tap('G'); run(5); check(!shows("watching") && lastToast.find("Stream over") == 0, "G ends it");
    run(4500); melee = true; run(20); check(!filming.empty(), "filming again");
    missionOn = true; run(5); check(filming.empty(), "a mission gives them back"); missionOn = false;
    run(4000); check(!filming.empty(), "and after it they film again"); dead = true; run(5); check(filming.empty(), "dying gives them back"); dead = false; melee = false;
    home(); enter(into("Social media"), "Post a selfie"); while (menuOpen()) tap(VK_BACK); run(600);
    check(lastToast.find("Yapline @") == 0 && filming.empty(), "a selfie posts and the pose ends");
    run(4500); melee = true; run(20); tap(VK_F5); enter(mainPage(), "Turn everything off"); while (menuOpen()) tap(VK_BACK); run(5);
    check(filming.empty() && !shows("watching") && entities.empty() && blipsMade.empty(), "Turn everything off cleans up");
    melee = false;
    { // comments, goals, trend, deal
      tap(VK_F5); Page &again = enter(mainPage(), "GTA 6 mode"); to(again, "GTA 6 mode"); tap(VK_RETURN); run(5); home(); tap(VK_F5);
      Page &p = into("Social media"); Page &posts = enter(p, "Recent posts"); Page &c = enter(posts, posts.items[0].label.c_str());
      check(c.items.size() >= 4, "a post has comments"); home();
      Page &l = enter(into("Social media"), "Followers"); check(l.items.size() == 11, "the goal ladder lists you, the rival and nine goals"); home();
      static int model; model = 0; fakes[id::GET_VEHICLE_CLASS_FROM_NAME] = [] { ret(model); };
      enter(into("Social media"), "Sponsor deal"); check(lastToast.find("Sponsor: Drive a sports car") == 0, "a sponsor offers a deal"); home();
      const int had = cash_; model = 6; inCar = 200; carSpeed = 10; run(1000); check(shows("Sponsor deal"), "the deal shows its bar");
      run(4500); check(cash_ >= had + 1500, "a minute in a sports car pays"); inCar = 0; model = 0;
      slide.x = 10;
      run(1500); const int before = cash_; inCar = 200; carSpeed = 20; run(120); inCar = 0; carSpeed = 10; slide.x = 0; run(900);
      check(cash_ >= before + 1000, "drifting on a drift day pays the trend"); check(lastToast.size() < 90, "cards stay short"); }
