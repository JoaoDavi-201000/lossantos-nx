#pragma once
#include "pause_character_catalog.h"
#include <cstddef>

namespace gtav::pause {
// 1..12: en ja de fr es it ko zh-Hant pt-BR zh-Hans pl ru
using CharacterLabels = std::array<std::string_view,12>;
struct CharacterName { std::string_view id; CharacterLabels names; };
constexpr std::size_t CharacterLanguage(uint32_t language) {
  return language >= 1 && language <= 12 ? language - 1 : 0;
}
inline constexpr CharacterLabels kSwitchCharacter = {"Switch character", "キャラクター切替", "Charakter wechseln", "Changer de personnage", "Cambiar de personaje", "Cambia personaggio", "캐릭터 전환", "切換角色", "Trocar personagem", "切换角色", "Zmień postać", "Сменить персонажа"};
inline constexpr CharacterLabels kInvincibilityLabel = {"Invincibility", "無敵", "Unverwundbarkeit", "Invincibilité", "Invencibilidad", "Invincibilità", "무적", "無敵", "Invencibilidade", "无敌", "Nietykalność", "Неуязвимость"};
inline constexpr std::array<CharacterName,kNpcModels.size()> kNpcNames{{
  {"s_f_y_cop_01", {"Policewoman", "女性警官", "Polizistin", "Policière", "Policía (mujer)", "Poliziotta", "여경", "女警", "Policial feminina", "女警", "Policjantka", "Полицейская"}},
  {"s_f_y_sheriff_01", {"Female deputy", "女性保安官補", "Hilfssheriffin", "Adjointe du shérif", "Ayudante del sheriff (mujer)", "Vicesceriffa", "여성 보안관보", "女副警長", "Auxiliar do xerife (mulher)", "女副警长", "Zastępczyni szeryfa", "Помощница шерифа"}},
  {"s_m_m_ciasec_01", {"IAA agent", "IAA捜査官", "IAA-Agent", "Agent de l’IAA", "Agente de la IAA", "Agente IAA", "IAA 요원", "IAA 探員", "Agente da IAA", "IAA 探员", "Agent IAA", "Агент IAA"}},
  {"s_m_m_fiboffice_01", {"FIB agent", "FIB捜査官", "FIB-Agent", "Agent du FIB", "Agente del FIB", "Agente FIB", "FIB 요원", "FIB 探員", "Agente do FIB", "FIB 探员", "Agent FIB", "Агент FIB"}},
  {"s_m_m_paramedic_01", {"Paramedic", "救急救命士", "Sanitäter", "Ambulancier", "Paramédico", "Paramedico", "구급대원", "救護員", "Paramédico", "急救员", "Ratownik medyczny", "Фельдшер"}},
  {"s_m_m_pilot_02", {"Pilot", "パイロット", "Pilot", "Pilote", "Piloto", "Pilota", "조종사", "飛行員", "Piloto", "飞行员", "Pilot", "Пилот"}},
  {"s_m_m_prisguard_01", {"Prison guard", "刑務官", "Gefängniswärter", "Gardien de prison", "Guardia de prisión", "Guardia carceraria", "교도관", "獄警", "Agente penitenciário", "狱警", "Strażnik więzienny", "Надзиратель"}},
  {"s_m_m_security_01", {"Security guard", "警備員", "Wachmann", "Agent de sécurité", "Vigilante", "Guardia giurata", "경비원", "保全人員", "Vigilante", "保安", "Ochroniarz", "Охранник"}},
  {"s_m_y_armymech_01", {"Army mechanic", "陸軍整備士", "Armeemechaniker", "Mécanicien militaire", "Mecánico militar", "Meccanico militare", "육군 정비병", "陸軍技師", "Mecânico militar", "陆军技师", "Mechanik wojskowy", "Военный механик"}},
  {"s_m_y_baywatch_01", {"Lifeguard", "ライフガード", "Rettungsschwimmer", "Maître-nageur", "Socorrista", "Bagnino", "인명 구조원", "救生員", "Salva-vidas", "救生员", "Ratownik wodny", "Спасатель"}},
  {"s_m_y_blackops_01", {"Merryweather mercenary", "メリーウェザー傭兵", "Merryweather-Söldner", "Mercenaire de Merryweather", "Mercenario de Merryweather", "Mercenario Merryweather", "메리웨더 용병", "梅利威瑟傭兵", "Mercenário da Merryweather", "梅利威瑟雇佣兵", "Najemnik Merryweather", "Наёмник Merryweather"}},
  {"s_m_y_cop_01", {"Policeman", "男性警官", "Polizist", "Policier", "Policía (hombre)", "Poliziotto", "남성 경찰관", "男警", "Policial masculino", "男警", "Policjant", "Полицейский"}},
  {"s_m_y_fireman_01", {"Firefighter", "消防士", "Feuerwehrmann", "Pompier", "Bombero", "Vigile del fuoco", "소방관", "消防員", "Bombeiro", "消防员", "Strażak", "Пожарный"}},
  {"s_m_y_hwaycop_01", {"Highway patrol officer", "高速道路警官", "Autobahnpolizist", "Policier autoroutier", "Policía de tráfico", "Agente della stradale", "고속도로 순찰대원", "公路巡警", "Policial rodoviário", "公路巡警", "Policjant drogówki", "Дорожный полицейский"}},
  {"s_m_y_marine_03", {"Marine", "海兵隊員", "Marineinfanterist", "Fusilier marin", "Infante de marina", "Fante di marina", "해병대원", "陸戰隊員", "Fuzileiro naval", "海军陆战队员", "Żołnierz piechoty morskiej", "Морпех"}},
  {"s_m_y_ranger_01", {"Park ranger", "自然保護官", "Parkwächter", "Garde forestier", "Guardabosques", "Guardia forestale", "공원 관리인", "護林員", "Guarda florestal", "护林员", "Strażnik leśny", "Лесничий"}},
  {"s_m_y_sheriff_01", {"Male deputy", "男性保安官補", "Hilfssheriff", "Adjoint du shérif", "Ayudante del sheriff (hombre)", "Vicesceriffo", "남성 보안관보", "男副警長", "Auxiliar do xerife (homem)", "男副警长", "Zastępca szeryfa", "Помощник шерифа"}},
  {"s_m_y_swat_01", {"SWAT officer", "SWAT隊員", "SWAT-Beamter", "Agent du SWAT", "Agente del SWAT", "Agente SWAT", "SWAT 대원", "SWAT 隊員", "Policial da SWAT", "SWAT 队员", "Funkcjonariusz SWAT", "Боец SWAT"}},
  {"s_m_y_uscg_01", {"Coast guard", "沿岸警備隊員", "Küstenwächter", "Garde-côte", "Guardacostas", "Guardia costiera", "해안 경비대원", "海巡隊員", "Guarda costeiro", "海岸警卫队员", "Strażnik wybrzeża", "Береговая охрана"}},
  {"g_f_y_ballas_01", {"Ballas woman", "バラスの女性", "Ballas-Mitglied (w)", "Membre des Ballas (F)", "Chica de los Ballas", "Ragazza dei Ballas", "발라스 여성 조직원", "巴勒幫女成員", "Integrante dos Ballas", "巴勒帮女成员", "Członkini Ballas", "Девушка из Ballas"}},
  {"g_f_y_vagos_01", {"Vagos woman", "バゴスの女性", "Vagos-Mitglied (w)", "Membre des Vagos (F)", "Chica de los Vagos", "Ragazza dei Vagos", "바고스 여성 조직원", "瓦格斯幫女成員", "Integrante dos Vagos", "瓦格斯帮女成员", "Członkini Vagos", "Девушка из Vagos"}},
  {"g_m_m_armgoon_01", {"Armenian mobster", "アルメニア系マフィア", "Armenischer Mafioso", "Mafieux arménien", "Mafioso armenio", "Mafioso armeno", "아르메니아 마피아", "亞美尼亞黑幫成員", "Mafioso armênio", "亚美尼亚黑帮成员", "Ormiański mafioso", "Армянский мафиози"}},
  {"g_m_m_chigoon_01", {"Triad member", "トライアド構成員", "Triadenmitglied", "Membre des Triades", "Miembro de las Tríadas", "Membro delle Triadi", "삼합회 조직원", "三合會成員", "Membro das Tríades", "三合会成员", "Członek Triady", "Член триады"}},
  {"g_m_y_azteca_01", {"Aztecas member", "アステカスのメンバー", "Aztecas-Mitglied", "Membre des Aztecas", "Miembro de los Aztecas", "Membro degli Aztecas", "아즈테카 조직원", "阿茲提克幫成員", "Membro dos Aztecas", "阿兹特克帮成员", "Członek Aztecas", "Член Aztecas"}},
  {"g_m_y_ballaorig_01", {"Ballas veteran", "バラスの古参", "Ballas-Veteran", "Vétéran des Ballas", "Veterano de los Ballas", "Veterano dei Ballas", "발라스 고참", "巴勒幫元老", "Veterano dos Ballas", "巴勒帮元老", "Weteran Ballas", "Ветеран Ballas"}},
  {"g_m_y_famca_01", {"Families member", "ファミリーズのメンバー", "Families-Mitglied", "Membre des Familles", "Miembro de las Familias", "Membro delle Famiglie", "패밀리 조직원", "家族幫成員", "Membro dos Families", "家族帮成员", "Członek Families", "Член Families"}},
  {"g_m_y_korean_01", {"Korean gangster", "韓国系ギャング", "Koreanischer Gangster", "Gangster coréen", "Pandillero coreano", "Gangster coreano", "한국계 조직원", "韓裔幫派成員", "Gângster coreano", "韩裔帮派成员", "Koreański gangster", "Корейский гангстер"}},
  {"g_m_y_lost_01", {"Lost biker", "ロストのバイカー", "Lost-Biker", "Motard des Lost", "Motero de los Lost", "Motociclista dei Lost", "로스트 바이커", "失落摩托幫成員", "Motoqueiro do Lost", "失落摩托帮成员", "Motocyklista Lost", "Байкер Lost"}},
  {"g_m_y_mexgoon_01", {"Vagos member", "バゴスの男", "Vagos-Mitglied", "Membre des Vagos", "Miembro de los Vagos", "Membro dei Vagos", "바고스 조직원", "瓦戈斯幫男子", "Membro dos Vagos", "瓦戈斯帮男子", "Członek Vagos", "Член «Вагос»"}},
  {"g_m_y_salvagoon_01", {"Marabunta Grande member", "マラブンタ・グランデ構成員", "Mitglied der Marabunta Grande", "Membre de Marabunta Grande", "Miembro de Marabunta Grande", "Membro dei Marabunta Grande", "마라분타 그란데 조직원", "馬拉本塔幫成員", "Membro da Marabunta Grande", "马拉本塔帮成员", "Członek Marabunta Grande", "Член «Марабунта Гранде»"}},
  {"s_m_y_prisoner_01", {"Prisoner", "囚人", "Häftling", "Prisonnier", "Preso", "Detenuto", "죄수", "囚犯", "Prisioneiro", "囚犯", "Więzień", "Заключённый"}},
  {"s_m_y_robber_01", {"Robber", "強盗", "Räuber", "Braqueur", "Atracador", "Rapinatore", "강도", "搶匪", "Assaltante", "劫匪", "Rabuś", "Грабитель"}},
  {"a_f_y_beach_01", {"Beachgoer (female)", "海水浴の女性", "Strandbesucherin", "Estivante", "Bañista (mujer)", "Bagnante (donna)", "해변의 여성", "海灘遊客（女）", "Banhista (mulher)", "海滩游客（女）", "Plażowiczka", "Отдыхающая на пляже"}},
  {"a_f_y_business_01", {"Businesswoman", "ビジネスウーマン", "Geschäftsfrau", "Femme d’affaires", "Empresaria", "Imprenditrice", "여성 사업가", "女企業家", "Empresária", "女企业家", "Bizneswoman", "Бизнесвумен"}},
  {"a_f_y_fitness_01", {"Fitness enthusiast", "トレーニング中の女性", "Fitnesssportlerin", "Sportive", "Deportista", "Sportiva", "운동하는 여성", "健身女子", "Atleta de academia", "健身女子", "Miłośniczka fitnessu", "Спортсменка"}},
  {"a_f_y_hipster_01", {"Hipster (female)", "ヒップスターの女性", "Hipsterin", "Hipster (F)", "Hípster (mujer)", "Hipster (donna)", "여성 힙스터", "潮女", "Hipster (mulher)", "潮女", "Hipsterka", "Хипстерша"}},
  {"a_f_y_tourist_01", {"Tourist (female)", "女性観光客", "Touristin", "Touriste (F)", "Turista (mujer)", "Turista (donna)", "여성 관광객", "女遊客", "Turista (mulher)", "女游客", "Turystka", "Туристка"}},
  {"a_m_m_business_01", {"Businessman", "ビジネスマン", "Geschäftsmann", "Homme d’affaires", "Empresario", "Imprenditore", "남성 사업가", "男企業家", "Empresário", "男企业家", "Biznesmen", "Бизнесмен"}},
  {"a_m_m_farmer_01", {"Farmer", "農家", "Landwirt", "Agriculteur", "Granjero", "Agricoltore", "농부", "農夫", "Fazendeiro", "农夫", "Rolnik", "Фермер"}},
  {"a_m_m_hillbilly_01", {"Hillbilly", "田舎者", "Hinterwäldler", "Péquenaud", "Paleto", "Campagnolo", "시골뜨기", "鄉巴佬", "Caipira", "乡巴佬", "Wieśniak", "Деревенщина"}},
  {"a_m_m_tourist_01", {"Tourist (male)", "男性観光客", "Tourist", "Touriste (H)", "Turista (hombre)", "Turista (uomo)", "남성 관광객", "男遊客", "Turista (homem)", "男游客", "Turysta", "Турист"}},
  {"a_m_o_tramp_01", {"Homeless man", "ホームレスの男性", "Obdachloser", "Sans-abri", "Hombre sin hogar", "Senzatetto", "노숙자", "流浪漢", "Morador de rua", "流浪汉", "Bezdomny", "Бездомный"}},
  {"a_m_y_beach_01", {"Beachgoer (male)", "海水浴の男性", "Strandbesucher", "Estivant", "Bañista (hombre)", "Bagnante (uomo)", "해변의 남성", "海灘遊客（男）", "Banhista (homem)", "海滩游客（男）", "Plażowicz", "Отдыхающий на пляже"}},
  {"a_m_y_golfer_01", {"Golfer", "ゴルファー", "Golfspieler", "Golfeur", "Golfista", "Golfista", "골프 선수", "高爾夫球手", "Golfista", "高尔夫球手", "Golfista", "Гольфист"}},
  {"a_m_y_hipster_01", {"Hipster (male)", "ヒップスターの男性", "Hipster", "Hipster (H)", "Hípster (hombre)", "Hipster (uomo)", "남성 힙스터", "潮男", "Hipster (homem)", "潮男", "Hipster", "Хипстер"}},
  {"a_m_y_musclbeac_01", {"Bodybuilder", "ボディビルダー", "Bodybuilder", "Culturiste", "Culturista", "Culturista", "보디빌더", "健美選手", "Fisiculturista", "健美选手", "Kulturysta", "Культурист"}},
  {"a_m_y_runner_01", {"Runner", "ランナー", "Läufer", "Coureur", "Corredor", "Corridore", "달리기 선수", "跑者", "Corredor", "跑者", "Biegacz", "Бегун"}},
  {"a_m_y_skater_01", {"Skateboarder", "スケーター", "Skater", "Skateur", "Patinador", "Skater", "스케이트보더", "滑板玩家", "Skatista", "滑板玩家", "Deskorolkarz", "Скейтер"}},
  {"a_m_y_surfer_01", {"Surfer", "サーファー", "Surfer", "Surfeur", "Surfista", "Surfista", "서퍼", "衝浪客", "Surfista", "冲浪者", "Surfer", "Сёрфер"}},
  {"s_m_m_doctor_01", {"Doctor", "医師", "Arzt", "Médecin", "Médico", "Medico", "의사", "醫生", "Médico", "医生", "Lekarz", "Врач"}},
  {"s_m_m_strperf_01", {"Street performer", "大道芸人", "Straßenkünstler", "Artiste de rue", "Artista callejero", "Artista di strada", "거리 공연가", "街頭藝人", "Artista de rua", "街头艺人", "Artysta uliczny", "Уличный артист"}},
  {"s_m_y_chef_01", {"Cook", "料理人", "Koch", "Cuisinier", "Cocinero", "Cuoco", "요리사", "廚師", "Cozinheiro", "厨师", "Kucharz", "Повар"}},
  {"s_m_y_construct_01", {"Construction worker", "建設作業員", "Bauarbeiter", "Ouvrier du bâtiment", "Obrero de construcción", "Muratore", "건설 노동자", "建築工人", "Operário da construção", "建筑工人", "Robotnik budowlany", "Строитель"}},
  {"s_m_y_dockwork_01", {"Dockworker", "港湾作業員", "Hafenarbeiter", "Docker", "Estibador", "Portuale", "부두 노동자", "碼頭工人", "Estivador", "码头工人", "Doker", "Докер"}},
  {"a_m_y_epsilon_01", {"Epsilon follower", "イプシロン信者", "Epsilon-Anhänger", "Adepte d’Epsilon", "Seguidor de Epsilon", "Seguace di Epsilon", "엡실론 신도", "埃普西隆信徒", "Seguidor de Epsilon", "埃普西隆信徒", "Wyznawca Epsilon", "Адепт «Эпсилона»"}},
  {"ig_amandatownley", {"Amanda De Santa", "アマンダ・デサンタ", "Amanda De Santa", "Amanda De Santa", "Amanda De Santa", "Amanda De Santa", "아만다 드 산타", "亞曼達・迪聖塔", "Amanda De Santa", "阿曼达·德圣塔", "Amanda De Santa", "Аманда Де Санта"}},
  {"ig_chef", {"Chef", "シェフ", "Chef", "Chef", "Chef", "Chef", "셰프", "大廚", "Chef", "大厨", "Chef", "Шеф"}},
  {"ig_davenorton", {"Dave Norton", "デイブ・ノートン", "Dave Norton", "Dave Norton", "Dave Norton", "Dave Norton", "데이브 노튼", "戴夫・諾頓", "Dave Norton", "戴夫·诺顿", "Dave Norton", "Дейв Нортон"}},
  {"ig_jimmydisanto", {"Jimmy De Santa", "ジミー・デサンタ", "Jimmy De Santa", "Jimmy De Santa", "Jimmy De Santa", "Jimmy De Santa", "지미 드 산타", "吉米・迪聖塔", "Jimmy De Santa", "吉米·德圣塔", "Jimmy De Santa", "Джимми Де Санта"}},
  {"ig_lamardavis", {"Lamar Davis", "ラマー・デイビス", "Lamar Davis", "Lamar Davis", "Lamar Davis", "Lamar Davis", "라마 데이비스", "拉瑪・戴維斯", "Lamar Davis", "拉玛·戴维斯", "Lamar Davis", "Ламар Дэвис"}},
  {"ig_lestercrest", {"Lester Crest", "レスター・クレスト", "Lester Crest", "Lester Crest", "Lester Crest", "Lester Crest", "레스터 크레스트", "萊斯特・克瑞斯特", "Lester Crest", "莱斯特·克雷斯特", "Lester Crest", "Лестер Крест"}},
  {"ig_nervousron", {"Ron Jakowski", "ロン・ジャコウスキー", "Ron Jakowski", "Ron Jakowski", "Ron Jakowski", "Ron Jakowski", "론 야코브스키", "榮恩・賈考斯基", "Ron Jakowski", "罗恩·雅科夫斯基", "Ron Jakowski", "Рон Яковски"}},
  {"ig_stevehains", {"Steve Haines", "スティーブ・ヘインズ", "Steve Haines", "Steve Haines", "Steve Haines", "Steve Haines", "스티브 헤인즈", "史提夫・海因斯", "Steve Haines", "史蒂夫·海因斯", "Steve Haines", "Стив Хейнс"}},
  {"ig_stretch", {"Stretch", "ストレッチ", "Stretch", "Stretch", "Stretch", "Stretch", "스트레치", "史崔奇", "Stretch", "斯崔奇", "Stretch", "Стретч"}},
  {"ig_tracydisanto", {"Tracey De Santa", "トレイシー・デサンタ", "Tracey De Santa", "Tracey De Santa", "Tracey De Santa", "Tracey De Santa", "트레이시 드 산타", "崔西・迪聖塔", "Tracey De Santa", "特蕾西·德圣塔", "Tracey De Santa", "Трейси Де Санта"}},
  {"ig_wade", {"Wade Hebert", "ウェイド・ハーバート", "Wade Hebert", "Wade Hebert", "Wade Hebert", "Wade Hebert", "웨이드 허버트", "韋德・赫伯特", "Wade Hebert", "韦德·赫伯特", "Wade Hebert", "Уэйд Хеберт"}},
  {"s_m_m_movalien_01", {"Alien", "宇宙人", "Außerirdischer", "Extraterrestre", "Alienígena", "Alieno", "외계인", "外星人", "Alienígena", "外星人", "Kosmita", "Инопланетянин"}},
  {"s_m_m_movspace_01", {"Astronaut", "宇宙飛行士", "Astronaut", "Astronaute", "Astronauta", "Astronauta", "우주비행사", "太空人", "Astronauta", "宇航员", "Astronauta", "Космонавт"}},
  {"s_m_y_clown_01", {"Clown", "ピエロ", "Clown", "Clown", "Payaso", "Clown", "광대", "小丑", "Palhaço", "小丑", "Klaun", "Клоун"}},
  {"s_m_y_mime", {"Mime", "パントマイム芸人", "Pantomime", "Mime", "Mimo", "Mimo", "마임 배우", "默劇演員", "Mímico", "哑剧演员", "Mim", "Мим"}},
  {"u_m_m_jesus_01", {"Jesus", "イエス", "Jesus", "Jésus", "Jesús", "Gesù", "예수", "耶穌", "Jesus", "耶稣", "Jezus", "Иисус"}},
  {"u_m_y_imporage", {"Impotent Rage", "インポテンマン", "Impotent Rage", "Impotent Rage", "Furia Impotente", "Impotent Rage", "임포텐트 레이지", "無能狂怒", "Fúria Impotente", "无能狂怒", "Impotent Rage", "Бессильная ярость"}},
  {"u_m_y_mani", {"Mani", "マニ", "Mani", "Mani", "Mani", "Mani", "마니", "馬尼", "Mani", "马尼", "Mani", "Мани"}},
  {"u_m_y_pogo_01", {"Pogo", "ポゴ", "Pogo", "Pogo", "Pogo", "Pogo", "포고", "波哥", "Pogo", "波哥", "Pogo", "Пого"}},
  {"u_m_y_zombie_01", {"Zombie", "ゾンビ", "Zombie", "Zombie", "Zombi", "Zombie", "좀비", "殭屍", "Zumbi", "僵尸", "Zombie", "Зомби"}},
}};
static_assert([] {
  for (std::size_t i = 0; i < kNpcModels.size(); ++i) {
    if (kNpcNames[i].id != kNpcModels[i].asset_id) return false;
    for (auto s : kNpcNames[i].names) if (s.empty()) return false;
    for (std::size_t j = 0; j < i; ++j)
      if (kNpcNames[i].id == kNpcNames[j].id) return false;
  }
  return true;
}(), "Character labels must match the full roster");
}  // namespace gtav::pause
