# Security architecture · proposal

Keep the current development build unchanged. For a production candidate, separate terminal transport, authorization, command parsing, staged listing changes and persistent storage. Apply policy to every command path, including pasted input and immediate expressions.

Treat USB as an external boundary. Review how program output could imitate control responses. Keep secrets and source out of routine logs. Protect backups on the host and define retention and deletion.

Check silicon revision, partition layout, boot recovery and key custody before considering secure boot, flash encryption or encrypted NVS. Do not apply irreversible provisioning to the development board as part of this archive.
