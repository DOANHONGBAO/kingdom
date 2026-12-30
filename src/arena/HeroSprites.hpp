// Original pixel art of the assassin, the hammer warlord, the blood count and the engineer, with
// their weapons, machines and skill cards. Included by Sprites.cpp, whose ink() explains the letters.
#pragma once
const Rows assassin{
    ".......####.....", //
    ".....##vvvv#....", //
    "....#vvxxxvv#...", //
    "...#vvxvvvvvv#..", //
    "...#vv#######v#.", //
    "...#vv#c##c##...", //
    "...#vvv####v#...", //
    ".##.#rrrrrrr#...", //
    "#rr##RrrrrR#....", //
    "#Rrrr#vxxv#.....", //
    ".#Rr#vxvvvv#....", //
    "..##svKyyKvs#...", //
    "...#.#vxxv#.#...", //
    "....#vvKKvv#....", //
    "....#vv##vv#....", //
};
const Rows warlord{
    "..#...........#..", //
    ".#w#..#####..#w#.", //
    ".#ww##kWWWk##ww#.", //
    "..#wwkWyyyWkww#..", //
    "...##yyyyyyy##...", //
    "....#ss#ss#s#....", //
    "....#sssssss#....", //
    "....#oyooyoo#....", //
    "..###oyyoyyo###..", //
    ".#WWkBoyyyoBWWk#.", //
    ".#kkKBboyobBkkK#.", //
    "..##sbbboobbs##..", //
    "..#ss#byyyb#ss#..", //
    "..#nN#yYyYy#Nn#..", //
    "...##BbbBbbB##...", //
    "....#BbBBbbB#....", //
};
const Rows count{
    "......######.....", //
    ".....#KKKKKK#....", //
    "....#KKkkKKKK#...", //
    "....#KKKwKwwK#...", //
    ".##.#KwwwwwwK#.##", //
    ".#r##w#r#w#rw##r#", //
    ".#Rr#wwwwwwww#rR#", //
    "..#Rr#ww##ww#rR#.", //
    "..#dRr#wwww#rRd#.", //
    ".#dRRr##ww##rRRd#", //
    ".#dRr#dwyywd#rRd#", //
    ".#dR#dddrrdddRd#.", //
    ".#dR#ddwddwddRd#.", //
    ".#dRs#dddddd#Rd#.", //
    ".#dR##dKddKd#Rd#.", //
    ".#dRr#dK##Kd#Rd#.", //
};
const Rows engineer{
    ".....#####......", //
    "....#YyyyY#.....", //
    "...#Yywwyyy#....", //
    "...#yyyyyyyy#...", //
    "..#YYYYYYYYYY#..", //
    "...#N#cc#cc#....", //
    "...#n#cw#cw#....", //
    "...#ns##s###....", //
    ".####sssssS#....", //
    "#kWk##oooo#.....", //
    "#WkK#onoono#....", //
    "#kKK#onnnnos#...", //
    "#kyK#nnyynns#...", //
    "#kKK#nNnnNn#....", //
    ".####nnnnnn#....", //
    "....#nN##nN#....", //
};
const Rows dagger{
    "..#..", //
    ".#w#.", //
    ".#wW#", //
    ".#wW#", //
    ".#wW#", //
    ".#wW#", //
    "#yyy#", //
    ".#N#.", //
    ".#N#.", //
    "..#..", //
};
const Rows hammer{
    ".###########.", //
    "#WWWWkkkkkkK#", //
    "#Wccckkcckkk#", //
    "#WkkcckckkkK#", //
    "#kkkkcccckkK#", //
    "#kkkkkcckkKK#", //
    ".####yYy####.", //
    "....#nN#.....", //
    "....#nN#.....", //
    "....#nN#.....", //
    "....#nN#.....", //
    "....#nN#.....", //
    "....#nN#.....", //
    "....#nN#.....", //
    "....#nN#.....", //
    "....#nN#.....", //
    "....#yY#.....", //
    ".....##......", //
};
const Rows scythe{
    "......#######...", //
    "....##wwwwwww##.", //
    "...#nWWWWWWWWWw#", //
    "..#NnWWW###RRRW#", //
    "...#Nn##....#RR#", //
    "...#Nn#......##.", //
    "...#Nn#.........", //
    "....#Nn#........", //
    "....#Nn#........", //
    "....#Nn#........", //
    "....#Nn#........", //
    ".....#Nn#.......", //
    ".....#Nn#.......", //
    ".....#Nn#.......", //
    ".....#Rr#.......", //
    ".....#Rr#.......", //
    "......#Nn#......", //
    "......#Nn#......", //
    "......#Nn#......", //
    ".......##.......", //
};
const Rows nailer{
    "..#########..", //
    ".#oooooookW##", //
    "#yoorrrookWW#", //
    "#yYoooooKKK#.", //
    ".##nN####....", //
    "..#nN#.......", //
    "..####.......", //
};
const Rows turret{
    "......######....", //
    ".....#oooook#...", //
    "..###oWWoookk###", //
    ".#kk#oWooooookW#", //
    ".#kk#orrrrrook#.", //
    "..###oooooooKK##", //
    ".....#KKKKKK#...", //
    "......#kkK#.....", //
    ".....#kWkkK#....", //
    "....#kk#K#kK#...", //
    "...#kk##K##kK#..", //
    "..#kk#.#K#.#kK#.", //
    "..###..###..###.", //
};
const Rows rocket{
    ".##........", //
    "#rr###.....", //
    ".#rWWWW##..", //
    ".#oWwwWrr#.", //
    ".#rWWWW##..", //
    "#rr###.....", //
    ".##........", //
};
const Rows smokeIcon{
    "......####......", //
    "....##pppp##....", //
    "...#pppxpppp#...", //
    "..#ppxpppppp##..", //
    ".#pppppppxpppp#.", //
    "#ppxpp####pppxp#", //
    "#pppp#vvvv#pppp#", //
    "#xpp#vxxvvv#ppp#", //
    ".#p#vv####vv#p#.", //
    ".#p#v#c##c#v#x#.", //
    "#ppp#v####v#ppp#", //
    "#pxpp#vvvv#ppxp#", //
    ".#pppp####pppp#.", //
    "..##ppxpppppp#..", //
    "....##ppppx##...", //
    "......#####.....", //
};
const Rows graze{
    ".............##.", //
    "............#w#.", //
    "...........#ww#.", //
    ".##.......#wW#..", //
    "#pp##....#wW#...", //
    ".##pp#..#wW#....", //
    "...##p##wW#.....", //
    ".###..#wW#......", //
    "#ppp##yW#.......", //
    ".###pyYy#.......", //
    "....#Yy##.......", //
    "...#nN#.##......", //
    "..#nN##pp#......", //
    ".#nN#..##pp##...", //
    ".##......##pp#..", //
    "...........##...", //
};
const Rows thunder{
    ".......#####....", //
    "......#yyyy#....", //
    ".....#ywyy#.....", //
    "....#ywyy#......", //
    "...#ywyy####....", //
    "..#ywwyyyyy#....", //
    "..#####wyy#.....", //
    ".....#wyy#......", //
    "....#wyy#.......", //
    "....#yy#........", //
    ".#.#yy#..#..#...", //
    "#c##y#..#c##c#..", //
    "#cc##.##ccccc#..", //
    ".#ccc#ccwwcc#...", //
    "..##ccwwwc##....", //
    "....######......", //
};
const Rows magnet{
    ".#####....#####.", //
    "#WWWW#....#WWWW#", //
    "#WWWW#.##.#WWWW#", //
    "#WWWk##y###WWWk#", //
    "######ywy#######", //
    "#rrrr#yy##rrrrR#", //
    "#rrrR###y#rrrrR#", //
    "#rrrR#.#y#rrrRR#", //
    "#rrrR#..##rrrRR#", //
    "#rrrrR#..#rrrRR#", //
    ".#rrrrR##rrrrR#.", //
    ".#rrrrrrrrrrrR#.", //
    "..#rrwrrrrrrR#..", //
    "...##rrrrrR##...", //
    ".....#RRRR#.....", //
    "......####......", //
};
const Rows tribute{
    ".......##.......", //
    "......#rr#......", //
    "......#rr#......", //
    ".....#rrrr#.....", //
    ".....#rwrr#.....", //
    "....#rwrrrr#....", //
    "...#rrwrrrrr#...", //
    "...#rwrrrrrR#...", //
    "...#rrrrrrRR#...", //
    "....#rrrrRR#....", //
    ".##..#####...##.", //
    "#yy##########yy#", //
    ".#yywyyyyyyyYY#.", //
    "..#YYyyyyyYYY#..", //
    "....##yyYY##....", //
    ".....######.....", //
};
const Rows bats{
    "................", //
    ".##..........##.", //
    "#dd##......##dd#", //
    "#ddrd#.##.#drdd#", //
    ".#dddd#dd#dddd#.", //
    ".#ddddddddddddd#", //
    "..#ddy#dd#ydd#..", //
    "..#d#dddddd#d#..", //
    "...#.#dwwd#.#...", //
    "......#dd#......", //
    ".##.#..##..##.#.", //
    "#rd#r#....#dr#d#", //
    "#rrrrr#..#rrrrr#", //
    ".#yry#....#yry#.", //
    "..#r#......#r#..", //
    "...#........#...", //
};
const Rows missile{
    "...........####.", //
    ".........##rrr#.", //
    "........#Wwrrr#.", //
    ".......#WwwWrr#.", //
    "......#WwccW##..", //
    "..##.#WwwcW#....", //
    ".#rr#WwwwW#.....", //
    "#rrr#WwwW#......", //
    "#rrWWwwW#.......", //
    ".##oWWW##.......", //
    ".#yo#Wrrr#......", //
    "#oyy##rrr#......", //
    "#wyo##.#rr#.....", //
    "#yo#....##......", //
    ".##.............", //
    "................", //
};
const Rows minefield{
    ".......##.......", //
    "......#rr#......", //
    "......#yr#......", //
    ".......##.......", //
    "....########....", //
    "..##kkkkkkkk##..", //
    ".#kkWWkkkkkkkK#.", //
    "#kkWkkkrrkkkkKK#", //
    "#kWkkkrywrkkkKK#", //
    "#kkkkkrrrrkkKKK#", //
    "#kkkkkkrrkkkKKK#", //
    ".#KKkkkkkkKKKK#.", //
    "#nn##KKKKKK##nn#", //
    ".#NNnn####nnNN#.", //
    "..##NNNNNNNN##..", //
    "....########....", //
};
const Rows assassinLegs[4]{
    {"....#vx##vx#....", "....#KK##KK#....", ".....##..##....."},
    {"...#vx#..#vx#...", "..#KK#....#KK#..", "...##......##..."},
    {"....#vx##vx#....", "....#KK##KK#....", ".....##..##....."},
    {".....#vxvx#.....", ".....#KKKK#.....", "......####......"},
};
const Rows warlordLegs[4]{
    {".....#kk#kk#.....", "....#KKK#KKK#....", ".....###.###....."},
    {"....#kk#.#kk#....", "...#KKK#.#KKK#...", "....###...###...."},
    {".....#kk#kk#.....", "....#KKK#KKK#....", ".....###.###....."},
    {"......#kkk#......", ".....#KKKKK#.....", "......#####......"},
};
const Rows countLegs[4]{
    {"#dRRr#KK##KK#Rd#.", "#dddd#KK##KK#dd#.", ".####.##..##.##.."},
    {"#dRR#KK#..#KK#d#.", "#ddd#KK#..#KK#d#.", ".###.##....##.#.."},
    {"#dRRr#KK##KK#Rd#.", "#dddd#KK##KK#dd#.", ".####.##..##.##.."},
    {"#dRRr##KKKK#RRd#.", ".#ddd##KKKK#ddd#.", "..###..####..##.."},
};
const Rows engineerLegs[4]{
    {"....#nn##nn#....", "....#NNN#NNN#...", ".....###.###...."},
    {"...#nn#..#nn#...", "..#NNN#..#NNN#..", "...###....###..."},
    {"....#nn##nn#....", "....#NNN#NNN#...", ".....###.###...."},
    {".....#nnnn#.....", ".....#NNNNN#....", "......#####....."},
};
const Rows mineBlink[2]{
    {"...##.##....", "..#kk#kk#...", ".#kWkkkkK#..", "#kWkRRkkkK#.", "#kkkRRkkKK#.", ".##########."},
    {"...##.##....", "..#kk#kk#...", ".#kWkkkkK#..", "#kWkrykkkK#.", "#kkkrrkkKK#.", ".##########."},
};
