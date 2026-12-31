#pragma once

/**
 * @brief 处理TSV到JSON的迁移
 */


class InteractionManager;
class FileManager;

bool handleTsvToJsonMigration(InteractionManager& interaction_manager,
                          FileManager& file_manager);



