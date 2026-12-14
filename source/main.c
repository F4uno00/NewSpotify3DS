#include <3ds.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

int main(void) {
    gfxInitDefault();
    consoleInit(GFX_TOP, NULL);
    printf("NewSpotify3DS 0.1.3 Alpha\n\nA: Audio test\nSTART: Exit\n");
    Result rc = -1;
    bool attempted = false;
    s16 *pcm = NULL;
    ndspWaveBuf wave = {0};
    while (aptMainLoop()) {
        hidScanInput();
        u32 keys=hidKeysDown();
        if(keys & KEY_START) break;
        if ((keys & KEY_A) && !attempted) {
            attempted = true;
            rc = ndspInit();
            if (R_SUCCEEDED(rc)) {
                pcm = linearAlloc(16000 * sizeof(s16));
                if (pcm) {
                    for (int i=0;i<16000;i++) pcm[i]=(s16)(3000*sin(6.28318530718*440*i/32000));
                    DSP_FlushDataCache(pcm,16000*sizeof(s16));
                    ndspChnSetRate(0,32000);
                    ndspChnSetFormat(0,NDSP_FORMAT_MONO_PCM16);
                    ndspSetOutputMode(NDSP_OUTPUT_STEREO);
                }
            }
            printf("NDSP: %08lX\n",(unsigned long)rc);
        }
        if((keys & KEY_A) && pcm) {
            ndspChnWaveBufClear(0);
            wave=(ndspWaveBuf){0};
            wave.data_vaddr=pcm;
            wave.nsamples=16000;
            ndspChnWaveBufAdd(0,&wave);
            printf("Audio test queued\n");
        }
        gfxFlushBuffers();
        gfxSwapBuffers();
        gspWaitForVBlank();
    }
    if(R_SUCCEEDED(rc)) { ndspChnWaveBufClear(0); ndspExit(); }
    if(pcm) linearFree(pcm);
    gfxExit();
    return 0;
}
