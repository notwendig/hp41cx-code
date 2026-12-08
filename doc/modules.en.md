# Expansion modules

[Deutsch](modules.de.md) · [README](../README.md)

## Configure modules

1. Press **F2** or choose **Module verwalten…** from the context menu.
2. Select your own `.mod`, `.rom`, `.41r` or `.hex` file. The preview shows its
   title, format and occupied ports; tooltips show page/bank assignments and metadata.
3. Choose **Speichern** (Save), exit with Escape and restart the application.
   **Abbrechen** (Cancel) discards edits; **Entfernen** (Remove) clears an assignment.

Files are not copied and must remain readable at their selected locations.
Absolute paths are stored in QSettings under `Modules/port1` through `Modules/port4`.
Every startup validates the complete configuration. An invalid configuration
produces a warning and starts the base firmware without any extra modules.
Use F2 to correct or remove assignments, then restart again.

Each port covers two 4K-word pages: 1 = 8/9, 2 = A/B, 3 = C/D, 4 = E/F.
Larger modules may occupy subsequent empty ports, stopping before the next
configured port. Conflicts prevent saving. Changes take effect at the next
application startup.

## File formats

- **MOD1/MOD2:** metadata, fixed/relative pages, page groups and up to four banks
  are supported. Each occupied page needs bank 1. Bank groups switch together;
  independent modules and system ROM remain separate.
- **ROM/41R:** consecutive pages of 8192 bytes (4096 ten-bit words, two bytes per
  word, most significant byte first) or 5120 bytes in MOD1 bit-stream format.
  Valid unpacked data takes precedence when the size is ambiguous.
  Convert other 5120-byte packing schemes before loading.
- **HEX:** four hexadecimal fields `bank page offset opcode`, for example
  `0 0 000 130`. Bank is 0–3, offset 000–FFF, opcode 000–3FF.
  Pages 0–7 are relative to the selected port; pages 8–F are fixed.
  Do not mix these variants. `#` starts a comment; omitted words are zero.
  Intel HEX is not supported.

Files are limited to 4 MiB. System pages 0–7, RAM/MLDL modules and MOD files
requiring extra hardware or memory are rejected. This feature does not add
printers, HP-IL, card readers or other peripherals. Existing emulator limitations
still apply; not every module program has been verified.

No additional module ROMs are bundled. Use files for which you have the necessary
rights. Format reference: MOD tools in the
[V41 source package](https://hp.giesselink.com/v41.htm).
