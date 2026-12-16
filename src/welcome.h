static void welcome(HDC dc)
{
    HFONT heading=font(25,700), body=font(18,600), small=font(15,500);
    HGDIOBJ old=SelectObject(dc,small);
    SetBkMode(dc,TRANSPARENT);
    box(dc,0,0,W,H,RGB(14,13,31));
    box(dc,3,3,W-6,H-6,RGB(128,101,135));
    box(dc,4,4,W-8,H-8,RGB(27,25,51));
    box(dc,4,4,W-8,67,RGB(52,41,82));
    box(dc,4,4,W-8,2,GOLD);
    label(dc,heading,23,11,TA_LEFT,WHITE,TXT("Debug settings","Настройки отладки","デバッグ設定"));
    label(dc,small,W-23,18,TA_RIGHT,GOLD,L"F12");
    label(dc,small,24,44,TA_LEFT,DIM,TXT("IaMP   /   Battle menu","IaMP   /   Меню боя","萃夢想   /   対戦メニュー"));
    for (int i=0;i<2;i++) {
        int y=86+i*52;
        if (row==i) {
            box(dc,14,y,W-28,46,RGB(78,61,110));
            box(dc,14,y,4,46,GOLD);
        }
        label(dc,body,27,y+10,TA_LEFT,row==i?GOLD:WHITE,i==0?
            TXT("Language / Язык","Язык / Language","言語 / Language"):TXT("Progress","Прогресс","セーブ先"));
        const WCHAR *option=i==0?TXT("English","Русский","日本語"):
            chosen_main?TXT("Main","Основной","通常"):TXT("Debug","Отладочный","デバッグ用");
        label(dc,body,321,y+10,TA_CENTER,MINT,option);
        label(dc,body,235,y+10,TA_CENTER,DIM,L"‹");
        label(dc,body,404,y+10,TA_CENTER,DIM,L"›");
    }
    bool later=ready && live_main!=chosen_main;
    label(dc,body,W/2,197,TA_CENTER,chosen_main?GOLD:MINT,chosen_main?L"score.dat":L"debug.dat");
    label(dc,small,W/2,226,TA_CENTER,WHITE,later?
        (live_main?TXT("Currently saving to score.dat","Сейчас игра пишет в score.dat","現在の保存先は score.dat です。"):
                   TXT("Currently saving to debug.dat","Сейчас игра пишет в debug.dat","現在の保存先は debug.dat です。")):
        chosen_main?
        TXT("Cheats will affect your main save.","Читы повлияют на основной прогресс.","チートの結果も通常のデータに保存されます。"):
        TXT("Your main save stays unchanged.","Основное сохранение останется без изменений.","通常のセーブデータには影響しません。"));
    label(dc,small,W/2,249,TA_CENTER,DIM,later?
        TXT("The selected file opens next launch.","Выбранный файл откроется при перезапуске.","次回の起動時に保存先が切り替わります。"):
        chosen_main?TXT("Shared with the regular game.","Общий файл с обычной игрой.","通常プレイと同じファイルを使います。"):
        TXT("Starts with a copy of your progress.","При создании копируется текущий прогресс.","新規作成時に通常のデータをコピーします。"));
    box(dc,22,288,W-44,40,row==2?GOLD:RGB(54,48,84));
    label(dc,body,W/2,295,TA_CENTER,row==2?RGB(31,23,47):WHITE,
        TXT("Save and continue","Сохранить и продолжить","保存して続ける"));
    label(dc,small,W/2,346,TA_CENTER,fault?GOLD:DIM,
        fault==1?TXT("Cannot save IaMP-debug.ini","Ошибка записи IaMP-debug.ini","IaMP-debug.ini を保存できません。"):
        fault==2?TXT("Cannot open save. Check the game folder.","Нет доступа к файлу прогресса.","セーブデータを開けません。"):
        TXT("↑ ↓  Select     ← →  Change     Enter  Confirm","↑ ↓  Выбор      ← →  Сменить      Enter  ОК","↑ ↓  選択     ← →  変更     Enter  決定"));
    SelectObject(dc,old);
    DeleteObject(heading); DeleteObject(body); DeleteObject(small);
}
