// The game's messages that name the console or its online service, in neutral words, in the
// order of the game's own table: English, Russian, German, Spanish, French, Italian, Japanese
// (\t in the Japanese ones is where a line may break). blades_data.cpp puts them in.
#pragma once

namespace blades::text
{
    struct Message { const char* id; const char* say[7]; };
    inline constexpr Message kMessages[] = {
        { "x360/liveNotConnected", {
            R"(You are not connected to the online service)",
            R"(Вы не подключены к сетевой службе)",
            R"(Du bist nicht mit dem Online-Dienst verbunden)",
            R"(No estás conectado al servicio en línea.)",
            R"(Vous n'êtes pas connecté au service en ligne)",
            R"(Non sei connesso al servizio online)",
            R"(オンラインサービスに\t接続していません)" } },
        { "network/disconnection", {
            R"(You have been disconnected from the online service. You must sign in to play online Outbreak games. You will now be returned to the Outbreak Menu.)",
            R"(Соединение с сетевой службой потеряно. Подключитесь, чтобы играть в режиме Вторжения. Вы будете возвращены в меню Вторжения.)",
            R"(Du wurdest vom Online-Dienst getrennt. Du musst dich anmelden, um Online-Kampagnen zu spielen. Du kehrst jetzt zum Kampagnen-Menü zurück.)",
            R"(Se ha perdido la conexión con el servicio en línea. Para jugar a juegos Estallido en línea, tienes que iniciar sesión. Ahora volverás al Menú Estallido.)",
            R"(Vous avez été déconnecté du service en ligne. Vous devez vous connecter afin de pouvoir accéder aux parties d'Invasion en ligne. Vous allez maintenant être renvoyé au menu Invasion.)",
            R"(Sei stato disconnesso dal servizio online. Devi accedere al servizio online per giocare online alla modalità Rivolta. Tornerai al menu della modalità Rivolta.)",
            R"(オンラインサービスへの\t接続が\t切断されました。\tオンラインで\tアウトブレイクゲームを\tプレイするには\tサインインする\t必要があります。\tアウトブレイクメニューに\t戻ります)" } },
        { "x360/waitWriting", {
            R"(Saving. Please don't close the game.)",
            R"(Идет сохранение. Не закрывайте игру.)",
            R"(Spiel wird gespeichert. Bitte beende das Spiel nicht.)",
            R"(Guardando. No cierres el juego.)",
            R"(Sauvegarde en cours. Ne fermez pas le jeu.)",
            R"(Salvataggio in corso. Non chiudere il gioco.)",
            R"(セーブ\t中です。\tゲームを\t終了しないでください)" } },
        { "message/autosaveWarning", {
            R"(This game uses an autosave feature. Do not close the game or turn off your system while saving.)",
            R"(В этой игре используется функция автосохранения. Во время сохранения не закрывайте игру и не выключайте систему.)",
            R"(Dieses Spiel verwendet eine automatische Speicherfunktion. Beende das Spiel beim Speichern nicht und schalte dein System nicht aus.)",
            R"(Este juego utiliza la función de autoguardado. No cierres el juego ni apagues el sistema mientras está guardando.)",
            R"(Ce jeu utilise une fonction de sauvegarde automatique. Ne pas fermer le jeu ni éteindre le système durant la sauvegarde.)",
            R"(Questo gioco usa una funzione di autosalvataggio. Non chiudere il gioco e non spegnere il sistema durante il salvataggio.)",
            R"(この\tゲームは\tオートセーブ\t機能を\t使用します。\tセーブ\t中は\tゲームを\t終了したり、\t電源を\t切ったり\tしないでください。\t )" } },
        { "x360/please_reconnect", {
            R"(Please reconnect the controller)",
            R"(Пожалуйста, проверьте подключение контроллера.)",
            R"(Schließe bitte den Controller erneut an)",
            R"(Por favor, vuelve a conectar el mando.)",
            R"(Veuillez reconnecter la manette)",
            R"(Ricollega il controller)",
            R"(コントローラを\t接続し\t直してください)" } },
        { "mainmenu/btnInviteParty", {
            R"(PARTY)", R"(КОМАНДА)", R"(PARTY)", R"(GRUPO)", R"(GROUPE D'AMIS)", R"(PARTY)", R"(パーティー)" } },
        { "mainmenu/btnParty", {
            R"(Invite Party)", R"(Пригласить команду)", R"(Party einladen)", R"(Invitar al grupo)",
            R"(Inviter le groupe d'amis)", R"(Invita il party)", R"(パーティーを\t招待する)" } },
        { "msgbox/btn_party", {
            R"(Invite Party)", R"(Пригласить команду)", R"(Party einladen)", R"(Invitar al grupo)",
            R"(Inviter le groupe d'amis)", R"(Invita il party)", R"(パーティーを\t招待する)" } },
        { "mainmenu/noOnlineWarning", {
            R"(You need to be connected to the online service to play missions with your friends and access leader boards.)",
            R"(Для прохождения миссий совместно с друзьями и доступа к списку лидеров вы должны быть подключены к сетевой службе.)",
            R"(Du musst mit dem Online-Dienst verbunden sein, um mit deinen Freunden Missionen zu spielen und auf Bestenlisten zuzugreifen.)",
            R"(Debes estar conectado al servicio en línea para jugar misiones con tus amigos y acceder a los marcadores.)",
            R"(Vous devez être connecté au service en ligne pour partager des missions avec vos amis et accéder aux classements.)",
            R"(Devi essere connesso al servizio online per affrontare missioni insieme ai tuoi amici e accedere alle classifiche.)",
            R"(フレンドと\t一緒に\tプレイして\tランキングボードに\tアクセスするには、\tオンラインサービスに\t接続しなければなりません。)" } },
        { "mainmenu/noMultiplayerPriv", {
            R"(An account limitation prevents you from using some of the game features.)",
            R"(Ограничение вашей учетной записи не позволяет вам использовать эту функцию.)",
            R"(Aufgrund einer Beschränkung deines Kontos sind einige Spielfunktionen nicht verfügbar.)",
            R"(Una limitación en la cuenta no te permitirá utilizar algunas funciones del juego.)",
            R"(Une limitation du compte vous empêche d'utiliser certaines options du jeu.)",
            R"(Una restrizione dell'account non ti consente di utilizzare questa funzione.)",
            R"(アカウントの\t制限により、\tこの\t機能は\tご\t使用に\tなれません)" } },
    };

    // Words of the console's in the other messages (the same file only).
    struct Word { const char* from; const char* to; };
    inline constexpr Word kWords[] = {
        { "Gamer Profile", "Player Profile" }, { "gamer profile", "player profile" }, { "Gamer Card", "Player Card" },
        { "ゲーマープロフィール", "プレイヤープロフィール" }, { "ゲーマー プロフィール", "プレイヤー プロフィール" },
        { "ゲーマーカード", "プレイヤーカード" },
    };
}
