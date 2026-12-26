#pragma once
#include <string_view>
namespace gtav::startup {
inline unsigned uiLanguage=0;
inline constexpr const char* uiText[][12]={
{"Configurações","Settings","設定","Einstellungen","Paramètres","Ajustes","Impostazioni","설정","設定","设置","Ustawienia","Настройки"},
{"CONFIGURAÇÃO INICIAL","INITIAL SETUP","初期設定","ERSTE EINRICHTUNG","CONFIGURATION INITIALE","CONFIGURACIÓN INICIAL","CONFIGURAZIONE INIZIALE","초기 설정","初始設定","初始设置","KONFIGURACJA POCZĄTKOWA","НАЧАЛЬНАЯ НАСТРОЙКА"},
{"Perfil gráfico","Graphics profile","グラフィック設定","Grafikprofil","Profil graphique","Perfil gráfico","Profilo grafico","그래픽 프로필","圖形設定檔","图形配置","Profil graficzny","Профиль графики"},
{"Idioma do jogo","Game language","ゲーム言語","Spielsprache","Langue du jeu","Idioma del juego","Lingua di gioco","게임 언어","遊戲語言","游戏语言","Język gry","Язык игры"},
{"Definir padrão","Set default","既定に設定","Als Standard festlegen","Définir par défaut","Fijar por defecto","Imposta predefinito","기본값 설정","設為預設","设为默认","Ustaw jako domyślne","По умолчанию"},
{"INICIAR JOGO","START GAME","ゲーム開始","SPIEL STARTEN","LANCER LE JEU","INICIAR JUEGO","AVVIA GIOCO","게임 시작","開始遊戲","开始游戏","ROZPOCZNIJ GRĘ","НАЧАТЬ ИГРУ"},
{"Default","Default","デフォルト","Standard","Par défaut","Predeterminado","Predefinito","기본값","預設","默认","Domyślny","Стандартный"},
{"Perfil inválido","Invalid profile","無効なプロファイル","Ungültiges Profil","Profil invalide","Perfil no válido","Profilo non valido","잘못된 프로필","設定檔無效","配置无效","Nieprawidłowy profil","Неверный профиль"},
{"Não foi possível salvar a configuração padrão.","Could not save defaults.","既定の設定を保存できません。","Standard konnte nicht gespeichert werden.","Enregistrement impossible.","No se pudo guardar.","Salvataggio non riuscito.","기본값 저장 실패","無法儲存預設值","无法保存默认值","Nie zapisano ustawień.","Не удалось сохранить настройки."},
{"Perfil indisponível","Profile unavailable. Choose another.","別の設定を選んでください。","Profil fehlt. Anderes wählen.","Profil indisponible. Choisissez-en un autre.","Perfil no disponible. Elige otro.","Profilo non disponibile. Scegline un altro.","다른 프로필을 선택하세요.","請選擇其他設定檔","请选择其他配置","Profil niedostępny. Wybierz inny.","Профиль недоступен. Выберите другой."},
{"Perfil e idioma padrão removidos. Selecione novamente.","Defaults cleared. Choose again.","既定の設定を解除しました。","Standard entfernt. Neu wählen.","Réglages effacés. Choisissez à nouveau.","Valores borrados. Elige de nuevo.","Preferenze rimosse. Scegli di nuovo.","기본값 해제됨. 다시 선택하세요.","已移除預設值，請重新選擇","已清除默认值，请重新选择","Usunięto ustawienia. Wybierz ponownie.","Настройки сброшены. Выберите снова."},
{"Revisão periódica do perfil padrão. Confirme ou escolha outro.","Confirm or change your default profile.","既定の設定を確認または変更してください。","Standardprofil bestätigen oder ändern.","Confirmez ou changez le profil par défaut.","Confirma o cambia el perfil.","Conferma o cambia il profilo.","기본 프로필 확인 또는 변경","確認或變更預設設定檔","确认或更改默认配置","Potwierdź lub zmień profil.","Подтвердите или смените профиль."},
{"Nenhum TOML encontrado. Default disponível.","No TOML found. Default available.","TOMLなし。既定値を使用できます。","Kein TOML. Standard verfügbar.","Aucun TOML. Profil par défaut disponible.","Sin TOML. Perfil predeterminado disponible.","Nessun TOML. Disponibile il predefinito.","TOML 없음. 기본값 사용 가능","找不到 TOML，可用預設值","未找到 TOML，可用默认值","Brak TOML. Dostępny profil domyślny.","Нет TOML. Доступен стандартный профиль."},
{"Falha ao atualizar preferências.","Could not update preferences. Select manually.","設定を更新できません。手動で選択してください。","Einstellungen nicht aktualisiert. Manuell wählen.","Échec de mise à jour. Sélection manuelle.","Error al actualizar. Selecciona manualmente.","Aggiornamento fallito. Seleziona manualmente.","설정 업데이트 실패. 직접 선택하세요.","更新失敗，請手動選擇","更新失败，请手动选择","Błąd zapisu. Wybierz ręcznie.","Ошибка обновления. Выберите вручную."}
};
inline const char* trStart(unsigned i){return uiText[i][uiLanguage];}
inline std::string_view startupNotice(std::string_view s){
 if(!uiLanguage||s.empty())return s;
 if(s.starts_with("Revisão"))return trStart(11);
 if(s.starts_with("Perfil e idioma"))return trStart(10);
 if(s.starts_with("Nenhum"))return trStart(12);
 if(s.starts_with("Perfil inválido"))return trStart(7);
 if(s.starts_with("Não foi possível salvar"))return trStart(8);
 if(s.starts_with("Falha")||s.starts_with("Não foi possível atualizar"))return trStart(13);
 return trStart(9);
}
}
namespace gtav::startup{
inline constexpr const char* languageNames[][12]={
{"Português (Brasil)","Inglês","Japonês","Alemão","Francês","Espanhol","Italiano","Coreano","Chinês tradicional","Chinês simplificado","Polonês","Russo"},
{"Portuguese (Brazil)","English","Japanese","German","French","Spanish","Italian","Korean","Traditional Chinese","Simplified Chinese","Polish","Russian"},
{"ポルトガル語（ブラジル）","英語","日本語","ドイツ語","フランス語","スペイン語","イタリア語","韓国語","繁体字中国語","簡体字中国語","ポーランド語","ロシア語"},
{"Portugiesisch (Brasilien)","Englisch","Japanisch","Deutsch","Französisch","Spanisch","Italienisch","Koreanisch","Chinesisch (traditionell)","Chinesisch (vereinfacht)","Polnisch","Russisch"},
{"Portugais (Brésil)","Anglais","Japonais","Allemand","Français","Espagnol","Italien","Coréen","Chinois traditionnel","Chinois simplifié","Polonais","Russe"},
{"Portugués (Brasil)","Inglés","Japonés","Alemán","Francés","Español","Italiano","Coreano","Chino tradicional","Chino simplificado","Polaco","Ruso"},
{"Portoghese (Brasile)","Inglese","Giapponese","Tedesco","Francese","Spagnolo","Italiano","Coreano","Cinese tradizionale","Cinese semplificato","Polacco","Russo"},
{"포르투갈어 (브라질)","영어","일본어","독일어","프랑스어","스페인어","이탈리아어","한국어","중국어 번체","중국어 간체","폴란드어","러시아어"},
{"葡萄牙文（巴西）","英文","日文","德文","法文","西班牙文","義大利文","韓文","繁體中文","簡體中文","波蘭文","俄文"},
{"葡萄牙语（巴西）","英语","日语","德语","法语","西班牙语","意大利语","韩语","繁体中文","简体中文","波兰语","俄语"},
{"Portugalski (Brazylia)","Angielski","Japoński","Niemiecki","Francuski","Hiszpański","Włoski","Koreański","Chiński tradycyjny","Chiński uproszczony","Polski","Rosyjski"},
{"Португальский (Бразилия)","Английский","Японский","Немецкий","Французский","Испанский","Итальянский","Корейский","Китайский традиционный","Китайский упрощённый","Польский","Русский"}};
}
