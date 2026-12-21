#if defined _SRC_CORE_DISCORD_LOG_INC
    #endinput
#endif
#define _SRC_CORE_DISCORD_LOG_INC

// ============================================================================
// Antrean Log Discord Asinkron (`discord_log_queue` -> dikonsumsi Bot Discord v2)
// Menggunakan 100% mysql_tquery + %e (0 %s) agar bebas blocking & SQL injection.
// ============================================================================

stock DiscordLog_Enqueue(const channelKey[], const title[], const body[], const colorHex[] = "#38BDF8", actorUserId = 0, actorCharId = 0)
{
    if (gDisableDiscordLogs || !Db_IsConnected()) return 0;

    new query[1024];
    if (actorUserId > 0 && actorCharId > 0)
    {
        mysql_format(gDbHandle, query, sizeof(query),
            "INSERT INTO discord_log_queue (channel_key, title, body, color_hex, actor_user_id, actor_char_id) VALUES ('%e', '%e', '%e', '%e', %d, %d)",
            channelKey, title, body, colorHex, actorUserId, actorCharId);
    }
    else if (actorUserId > 0)
    {
        mysql_format(gDbHandle, query, sizeof(query),
            "INSERT INTO discord_log_queue (channel_key, title, body, color_hex, actor_user_id, actor_char_id) VALUES ('%e', '%e', '%e', '%e', %d, NULL)",
            channelKey, title, body, colorHex, actorUserId);
    }
    else
    {
        mysql_format(gDbHandle, query, sizeof(query),
            "INSERT INTO discord_log_queue (channel_key, title, body, color_hex, actor_user_id, actor_char_id) VALUES ('%e', '%e', '%e', '%e', NULL, NULL)",
            channelKey, title, body, colorHex);
    }

    mysql_tquery(gDbHandle, query);
    return 1;
}
