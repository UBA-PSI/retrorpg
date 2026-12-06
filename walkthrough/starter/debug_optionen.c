/* Nur fuer "make debug" (wird zu stufe1_debug bis stufe3_debug dazugebaut), hier muessen Sie nichts aendern.
 *
 * Unter Linux sucht der AddressSanitizer beim Beenden auch nach Speicherlecks. Dabei meldet er Speicher,
 * den fremde Bibliotheken (X11, Grafiktreiber, Ton) nicht freigeben. Diese Meldungen blendet die Liste
 * unten aus. Lecks aus Ihrem eigenen Code meldet er weiterhin. */
const char *__lsan_default_suppressions(void);

const char *__lsan_default_suppressions(void)
{
    return "leak:libX11\n"
           "leak:libxcb\n"
           "leak:libGL\n"
           "leak:libEGL\n"
           "leak:dri\n"
           "leak:libgallium\n"
           "leak:libLLVM\n"
           "leak:libdrm\n"
           "leak:libwayland\n"
           "leak:libasound\n"
           "leak:libpulse\n"
           "leak:libdbus\n"
           "leak:glfw\n";
}
