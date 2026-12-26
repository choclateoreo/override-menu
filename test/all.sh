#!/bin/sh
# Runs every offline test, a few at a time. Use after build.bat.
cd "$(dirname "$0")/.."
rm -f build/t_*.txt
{ for m in crawl chaos slow switch real fight tricks six budget jobs races heists cops empire games powers stunts gadgets storms camera social wildlife streetlife partner daily moves hud chatter police beach phone driving night services burgle looks alive story loot "mash 1" "mash 2" "mash 3"; do echo "$m"; done
  [ -f test/extra_test.h ] && echo look; echo "screens build/shots"
  for m in "Jobs" "Street races" "Heists" "Be a cop" "Businesses" "Minigames" "Superpowers" "Stunts and drifting" "Gadgets" "Storms" "Camera" "Social media" "Wildlife" "Street life" "Partner" "Daily life" "Body moves" "GTA 6 screen" "Street talk" "Police tactics" "Beach life" "Phone" "GTA 6 driving" "Nightlife" "Services" "House break-ins" "Looks" "Living city" "Missions" "Loot and bags"; do echo "press '$m'"; done
} | tr '\n' '\0' | xargs -0 -P 8 -I{} sh -c 'n=$(echo "$1" | tr -dc a-zA-Z0-9); eval "timeout 110 ./build/test.exe $1" > "build/t_$n.txt" 2>&1 || echo "FAIL $n stopped with $?" >> "build/t_$n.txt"' _ {}
grep -hE 'FAIL|failed|pressed |calls a frame' build/t_*.txt | sort | uniq -c | sort -rn | head -${1:-70}
python -X utf8 tools/names.py | tail -5         # names of people, cars, animations and sounds that GTA V does not have
