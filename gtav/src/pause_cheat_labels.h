#pragma once
#include "pause_character_names.h"
namespace gtav::pause {
struct CheatLabel {std::string_view id; CharacterLabels names;};
inline constexpr CheatLabel cheatLabels[]={
  {"INVINCIBILITY",{"Invincibility (5 min)","無敵（5分）","Unverwundbarkeit (5 Min.)","Invincibilité (5 min)","Invencibilidad (5 min)","Invincibilità (5 min)","무적 (5분)","無敵（5 分鐘）","Invencibilidade (5 min)","无敌（5 分钟）","Nietykalność (5 min)","Неуязвимость (5 мин)"}},
  {"HEALTH_ARMOR",{"Max health and armor","体力とアーマーを全回復","Volle Gesundheit und Panzerung","Santé et armure au maximum","Salud y blindaje al máximo","Salute e armatura al massimo","체력과 방탄복 최대","生命與護甲全滿","Vida e colete no máximo","生命与护甲全满","Pełne zdrowie i pancerz","Полное здоровье и броня"}},
  {"WEAPONS",{"Weapons and ammo","武器と弾薬","Waffen und Munition","Armes et munitions","Armas y munición","Armi e munizioni","무기와 탄약","武器與彈藥","Armas e munição","武器与弹药","Broń i amunicja","Оружие и патроны"}},
  {"ABILITY",{"Recharge special ability","特殊スキル回復","Spezialfähigkeit aufladen","Recharger la compétence spéciale","Recargar habilidad especial","Ricarica abilità speciale","특수 능력 충전","補充特殊能力","Recarregar habilidade especial","补充特殊能力","Odnów zdolność specjalną","Восстановить спецспособность"}},
  {"WANTED_DOWN",{"Lower wanted level","手配度を下げる","Fahndungslevel senken","Réduire l’indice de recherche","Reducir nivel de búsqueda","Riduci livello di sospetto","수배 레벨 낮추기","降低通緝等級","Diminuir nível de procurado","降低通缉等级","Obniż poziom poszukiwań","Снизить уровень розыска"}},
  {"WANTED_UP",{"Raise wanted level","手配度を上げる","Fahndungslevel erhöhen","Augmenter l’indice de recherche","Aumentar nivel de búsqueda","Aumenta livello di sospetto","수배 레벨 높이기","提高通緝等級","Aumentar nível de procurado","提高通缉等级","Zwiększ poziom poszukiwań","Повысить уровень розыска"}},
  {"WEATHER",{"Change weather","天候を変える","Wetter ändern","Changer la météo","Cambiar clima","Cambia meteo","날씨 변경","變更天氣","Mudar clima","更改天气","Zmień pogodę","Сменить погоду"}},
  {"SLOWMO",{"Slow motion","スローモーション","Zeitlupe","Ralenti","Cámara lenta","Rallentatore","슬로 모션","慢動作","Câmera lenta","慢动作","Zwolnione tempo","Замедление времени"}},
  {"SLOWMO_AIM",{"Slow motion aim","照準時スローモーション","Zielen in Zeitlupe","Visée au ralenti","Apuntar a cámara lenta","Mira al rallentatore","슬로 모션 조준","慢動作瞄準","Mira em câmera lenta","慢动作瞄准","Celowanie w zwolnionym tempie","Замедление при прицеливании"}},
  {"EXPLOSIVE_AMMO",{"Explosive ammo","炸裂弾","Explosivmunition","Munitions explosives","Balas explosivas","Proiettili esplosivi","폭발탄","爆炸彈藥","Munição explosiva","爆炸弹药","Wybuchowa amunicja","Разрывные пули"}},
  {"FLAMING_BULLETS",{"Flaming bullets","焼夷弾","Brandmunition","Balles incendiaires","Balas incendiarias","Proiettili incendiari","소이탄","燃燒彈","Balas incendiárias","燃烧弹","Pociski zapalające","Зажигательные пули"}},
  {"EXPLOSIVE_MELEE",{"Explosive melee","爆発する格闘攻撃","Explosive Nahkampfangriffe","Coups explosifs","Golpes explosivos","Colpi esplosivi","폭발 근접 공격","爆炸近戰攻擊","Golpes explosivos","爆炸近战攻击","Wybuchowe ciosy","Взрывные удары"}},
  {"SUPER_JUMP",{"Super jump","スーパージャンプ","Supersprung","Super saut","Supersalto","Super salto","슈퍼 점프","超級跳躍","Superpulo","超级跳跃","Superskok","Суперпрыжок"}},
  {"FAST_RUN",{"Fast run","高速走行","Schnell laufen","Course rapide","Correr rápido","Corsa veloce","빠른 달리기","快速奔跑","Corrida rápida","快速奔跑","Szybki bieg","Быстрый бег"}},
  {"FAST_SWIM",{"Fast swim","高速水泳","Schnell schwimmen","Nage rapide","Nadar rápido","Nuoto veloce","빠른 수영","快速游泳","Nado rápido","快速游泳","Szybkie pływanie","Быстрое плавание"}},
  {"SKYFALL",{"Skyfall","上空から落下","Himmelssturz","Chute libre","Caída libre","Caduta libera","고공 낙하","高空墜落","Queda livre","高空坠落","Swobodny spadek","Падение с неба"}},
  {"DRUNK",{"Drunk mode","酔っ払いモード","Betrunken","Mode ivre","Modo borracho","Modalità ubriaco","만취 모드","醉酒模式","Modo bêbado","醉酒模式","Tryb pijanego","Режим опьянения"}},
  {"MOON_GRAVITY",{"Moon gravity","月面重力","Mondschwerkraft","Gravité lunaire","Gravedad lunar","Gravità lunare","달 중력","月球重力","Gravidade lunar","月球重力","Księżycowa grawitacja","Лунная гравитация"}},
  {"SLIDEY_CARS",{"Slippery cars","滑る車","Rutschige Autos","Voitures dérapantes","Coches resbaladizos","Auto scivolose","미끄러운 자동차","車輛打滑","Carros escorregadios","车辆打滑","Śliskie auta","Скользкие машины"}},
  {"PARACHUTE",{"Parachute","パラシュート","Fallschirm","Parachute","Paracaídas","Paracadute","낙하산","降落傘","Paraquedas","降落伞","Spadochron","Парашют"}},
  {"BUZZARD",{"Buzzard","Buzzard","Buzzard","Buzzard","Buzzard","Buzzard","Buzzard","Buzzard","Buzzard","Buzzard","Buzzard","Buzzard"}},
  {"COMET",{"Comet","Comet","Comet","Comet","Comet","Comet","Comet","Comet","Comet","Comet","Comet","Comet"}},
  {"SANCHEZ",{"Sanchez","Sanchez","Sanchez","Sanchez","Sanchez","Sanchez","Sanchez","Sanchez","Sanchez","Sanchez","Sanchez","Sanchez"}},
  {"TRASHMASTER",{"Trashmaster","Trashmaster","Trashmaster","Trashmaster","Trashmaster","Trashmaster","Trashmaster","Trashmaster","Trashmaster","Trashmaster","Trashmaster","Trashmaster"}},
  {"LIMO",{"Limousine","リムジン","Limousine","Limousine","Limusina","Limousine","리무진","豪華禮車","Limusine","豪华轿车","Limuzyna","Лимузин"}},
  {"STUNT_PLANE",{"Stunt plane","スタント飛行機","Kunstflugzeug","Avion de voltige","Avioneta acrobática","Aereo acrobatico","곡예 비행기","特技飛機","Avião de acrobacias","特技飞机","Samolot akrobacyjny","Трюковой самолёт"}},
  {"CADDY",{"Caddy","Caddy","Caddy","Caddy","Caddy","Caddy","Caddy","Caddy","Caddy","Caddy","Caddy","Caddy"}},
  {"RAPID_GT",{"Rapid GT","Rapid GT","Rapid GT","Rapid GT","Rapid GT","Rapid GT","Rapid GT","Rapid GT","Rapid GT","Rapid GT","Rapid GT","Rapid GT"}},
  {"DUSTER",{"Duster","Duster","Duster","Duster","Duster","Duster","Duster","Duster","Duster","Duster","Duster","Duster"}},
  {"PCJ600",{"PCJ-600","PCJ-600","PCJ-600","PCJ-600","PCJ-600","PCJ-600","PCJ-600","PCJ-600","PCJ-600","PCJ-600","PCJ-600","PCJ-600"}},
  {"BMX",{"BMX","BMX","BMX","BMX","BMX","BMX","BMX","BMX","BMX","BMX","BMX","BMX"}},
  {"HERO",{"Return to protagonist","主人公に戻る","Zur Hauptfigur zurück","Revenir au protagoniste","Volver al protagonista","Torna al protagonista","주인공으로 돌아가기","切換回主角","Voltar ao protagonista","切换回主角","Wróć do bohatera","Вернуться к герою"}},
  {"BACK",{"Back","戻る","Zurück","Retour","Volver","Indietro","뒤로","返回","Voltar","返回","Wstecz","Назад"}},
  {"BILINEAR",{"Bilinear","バイリニア","Bilinear","Bilinéaire","Bilineal","Bilineare","쌍선형","雙線性","Bilinear","双线性","Dwuliniowy","Билинейный"}},
  {"QUEUED",{"Resume to apply","再開すると適用","Zum Anwenden fortsetzen","Reprenez pour appliquer","Reanuda para aplicar","Riprendi per applicare","재개 시 적용","繼續遊戲後套用","Volte ao jogo para aplicar","继续游戏后应用","Wznów, aby zastosować","Продолжите игру для применения"}},
  {"RESET",{"Hold to reset", "長押しでリセット", "Zum Zurücksetzen halten", "Maintenir pour réinitialiser", "Mantén para restablecer", "Tieni premuto per ripristinare", "길게 눌러 초기화", "按住重設", "Segure para restaurar o padrão", "按住重置", "Przytrzymaj, aby przywrócić", "Удерживать для сброса"}},
  {"INVISIBLE",{"Invisibility", "透明化", "Unsichtbarkeit", "Invisibilité", "Invisibilidad", "Invisibilità", "투명화", "隱形", "Invisibilidade", "隐身", "Niewidzialność", "Невидимость"}},
  {"VISIBLE",{"Restore visibility", "透明化を解除", "Wieder sichtbar werden", "Redevenir visible", "Volver a ser visible", "Torna visibile", "투명화 해제", "解除隱形", "Voltar a ficar visível", "解除隐身", "Przywróć widoczność", "Вернуть видимость"}},
  {"MONEY",{"Add money","所持金を追加","Geld hinzufügen","Ajouter de l’argent","Añadir dinero","Aggiungi denaro","현금 추가","增加金錢","Adicionar dinheiro","增加金钱","Dodaj pieniądze","Добавить деньги"}},
};
inline constexpr unsigned kCodeCount=31,kInvisibleRow=32,kHeroRow=33;
static_assert(std::size(cheatLabels)==39 && cheatLabels[kCodeCount].id=="HERO");
inline std::string_view CheatLabelAt(unsigned n,uint32_t lang){
 return cheatLabels[n].names[CharacterLanguage(lang)];
}
}
