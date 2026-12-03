#pragma once

class InteractionManager;
class FileManager;

bool handleTsvToJsonMigration(InteractionManager& interaction_manager,
                          FileManager& file_manager);



