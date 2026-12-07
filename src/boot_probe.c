/* A launch-only test: no network, filesystem, logging or download workers. */
#include <orbis/libkernel.h>

int main(void)
{
    static OrbisNotificationRequest request = {
        .targetId = -1,
        .message = "PS4DM diagnostico b2: executavel abriu. Pode fechar este aplicativo.",
    };
    sceKernelSendNotificationRequest(0, &request, sizeof(request), 0);
    for (;;) sceKernelUsleep(1000000);
    return 0;
}
