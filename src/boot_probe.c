/* A launch-only test: no network, filesystem, logging or download workers. */
#include <orbis/libkernel.h>

int main(void)
{
    static OrbisNotificationRequest request = {
        .targetId = -1,
#if defined(PS4DM_LARGE_INSTALL_FIXTURE)
        .message = "Caramelo: teste de PKG acima de 4 GiB abriu. Pode fechar este aplicativo.",
#elif defined(PS4DM_CANCEL_INSTALL_FIXTURE)
        .message = "Caramelo: teste de cancelamento concluiu a instalacao. Pode fechar este aplicativo.",
#elif defined(PS4DM_NATIVE_INSTALL_FIXTURE)
        .message = "Caramelo: teste pelo controle abriu. Pode fechar este aplicativo.",
#elif defined(PS4DM_INSTALL_FIXTURE)
        .message = "Caramelo: teste de instalacao abriu. Pode fechar este aplicativo.",
#else
        .message = "PS4DM diagnostico b2: executavel abriu. Pode fechar este aplicativo.",
#endif
    };
    sceKernelSendNotificationRequest(0, &request, sizeof(request), 0);
    for (;;) sceKernelUsleep(1000000);
    return 0;
}
