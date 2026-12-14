#pragma once
// A coprime stride visits each index once, including non-prime list sizes.
static int musicStride(int count,unsigned seed){
 if(count<=1)return 1;
 int step=1+seed%(count-1);
 for(;;){
  int a=count,b=step;
  while(b){int r=a%b;a=b;b=r;}
  if(a==1)return step;
  if(++step==count)step=1;
 }
}
