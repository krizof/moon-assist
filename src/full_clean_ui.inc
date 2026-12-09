static void drawFullClean(float x,float y,float w,float h){
 char b[400];float left=x+30,top=y+105,inner=w-60;
 card((Rect){left,top,inner,112});txt(left+20,top+12,inner-40,"ПОЛНАЯ ОЧИСТКА ЛУНЫ",TEXT,2);
 int cleared=fullCleanTotal-fullCleanRemaining;
 snprintf(b,sizeof(b),"Очищено: %d / %d секторов   ·   Осталось: %d",cleared,fullCleanTotal,fullCleanRemaining);
 txt(left+20,top+54,inner-40,b,TEXT,0);
 float progress=fullCleanTotal?(float)cleared/fullCleanTotal:0;
 fill((Rect){left+20,top+91,inner-40,4},EDGE);fill((Rect){left+20,top+91,(inner-40)*progress,4},CYAN);
 txt(left,top+133,inner,"ТУРБО · ускоренная очистка с ограничением нагрузки на кадр.",TEXT,1);
 txt(left,top+167,inner,"Очистка сохраняется в этой сессии. Пауза останавливает следующие порции; уже очищенное не возвращается.",AMBER,0);
 txt(left,top+195,inner,"Игра может начислять свои награды за участки. Режим не открывает флаги и места интереса.",MUTED,0);
 txt(left,top+223,inner,"После выхода режим выключится. Сохранение прогресса выполняет сама игра.",MUTED,0);
 const char *status=fullCleanState==FC_RUNNING?"ОЧИСТКА ИДЁТ":fullCleanState==FC_PAUSED?"НА ПАУЗЕ":fullCleanState==FC_DONE?"ЛУНА ОЧИЩЕНА":fullCleanState==FC_ERROR?"ОЧИСТКА ОСТАНОВЛЕНА":"РЕЖИМ ВЫКЛЮЧЕН";
 txt(left,top+267,inner,status,fullCleanState==FC_RUNNING?CYAN:TEXT,1);
 if(fullCleanReason[0])txt(left,top+297,inner,fullCleanReason,AMBER,0);
 if(!coopAllowsFullClean()){
  txt(left,top+340,inner,"Полная очистка доступна на своей Луне, пока играешь один. Запуск — вручную.",AMBER,0);return;
 }
 if(fullCleanState==FC_RUNNING){
  if(button((Rect){left,top+340,230,42},"Пауза",1)){fullCleanCommand=2;fullCleanConfirm=0;}
 }else if(fullCleanState!=FC_DONE){
  if(fullCleanConfirm){
   txt(left,top+320,inner,"Запустить очистку именно этого сохранения?",AMBER,0);
   if(button((Rect){left,top+354,260,42},"Да, очистить эту Луну",1)){fullCleanCommand=1;fullCleanConfirm=0;}
   if(button((Rect){left+274,top+354,150,42},"Отмена",0))fullCleanConfirm=0;
  }else if(button((Rect){left,top+340,260,42},fullCleanState==FC_PAUSED?"Продолжить очистку":"Очистить всю Луну",0)){
   if(fullCleanState==FC_PAUSED)fullCleanCommand=1;else fullCleanConfirm=1;
  }
 }
 if(fullCleanApplied){snprintf(b,sizeof(b),"Обработано режимом: %d  ·  Среднее время сектора: %.2f мс",fullCleanApplied,fullCleanMs/fullCleanApplied);txt(left,top+417,inner,b,MUTED,0);}
}
