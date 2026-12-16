# EVOSTATE launcher-update

Workers Static Assets publishes only the installer, two JSON documents and 14 runtime files. The base package supplies libcef.dll and locales. SampVoice Plus is embedded in the installer. Keep its metadata outside the CEF file list because the launcher rejects unrelated root files.

From the repository root, use Node 22+ and Wrangler 4.175.0. Supply the verified GTA directory containing the runtime files. The builder also needs the local release installer and the corresponding Tauri release executable.

```powershell
node launcher/worker/build.mjs "D:\gta\GTA SAMP ORI"
npx wrangler@4.175.0 deploy --dry-run --config launcher/worker/wrangler.jsonc
```

After publication approval run `npx wrangler@4.175.0 deploy --config launcher/worker/wrangler.jsonc` and `node launcher/worker/verify.mjs`. Keep the previous Worker version available for rollback. Never publish the workspace or GTA directory directly.
