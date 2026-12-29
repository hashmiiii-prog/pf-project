#include <stdio.h>
#include <string.h>

#define MAX_TEAMS 16
#define MAX_PLAYERS 5
#define BAN_LIMIT 3
#define NAME_SIZE 50
#define NAME_LIMIT 12
#define ID_SIZE 25
#define ID_LIMIT 5
#define SAVE_FILE "teams_save.bin"
#define REPORT_FILE "tournament_list.txt"

struct Player {
    char id[ID_SIZE];
    char name[NAME_SIZE];
    int role;
};

struct Team {
    int number;
    char name[NAME_SIZE];
    struct Player players[MAX_PLAYERS];
    int playerCount;
    int strikes;
    int banned;
    int used;
};

struct Team teams[MAX_TEAMS];
const char roleName[][10] = {"Unknown", "IGL", "Fragger", "Support", "Sniper", "Flex"};
const char statusName[][7] = {"ACTIVE", "BANNED"};

void clearLine(void)
{
    int ch = getchar();
    while (ch != '\n' && ch != EOF) {
        ch = getchar();
    }
}

int readID(char id[])
{
    int i;
    while (1) {
        printf("Player ID (1-5 digits): ");
        if (fgets(id, ID_SIZE, stdin) == NULL) {
            return 0;
        }

        i = 0;
        while (id[i] >= '0' && id[i] <= '9') {
            i++;
        }
        if (i > 0 && i <= ID_LIMIT && id[i] == '\n') {
            id[i] = '\0';
            return 1;
        }
        if (id[0] == '\0' || id[strlen(id) - 1] != '\n') {
            clearLine();
        }
        puts("Enter 1 to 5 digits only.");
    }
}

int readName(char name[])
{
    int i, valid, hasLetterOrDigit;

    while (1) {
        if (fgets(name, NAME_SIZE, stdin) == NULL) {
            return 0;
        }
        int length = strlen(name);
        if (length == 0 || name[length - 1] != '\n') {
            clearLine();
            printf("Maximum 12 characters. Try again: ");
            continue;
        }
        name[length - 1] = '\0';
        if (strlen(name) > NAME_LIMIT) {
            printf("Maximum 12 characters. Try again: ");
            continue;
        }
        valid = 1;
        hasLetterOrDigit = 0;

        for (i = 0; name[i] != '\0'; i++) {
            char c = name[i];
            if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
                (c >= '0' && c <= '9')) {
                hasLetterOrDigit = 1;
            } else if (c != ' ') {
                valid = 0;
                break;
            }
        }

        if (valid && hasLetterOrDigit) {
            return 1;
        }
        printf("Use letters, digits and spaces only. Enter a nonblank name: ");
    }
}

int readNumber(void)
{
    char line[NAME_SIZE];
    int i, number = 0;
    if (fgets(line, NAME_SIZE, stdin) == NULL) {
        return -2;
    }
    int length = strlen(line);
    if (length == 0 || line[length - 1] != '\n') {
        clearLine();
        return -1;
    }
    line[length - 1] = '\0';

    if (line[0] == '\0') {
        return -1;
    }
    for (i = 0; line[i] != '\0'; i++) {
        if (i >= 2 || line[i] < '0' || line[i] > '9') {
            return -1;
        }

        number = number * 10 + (line[i] - '0');
    }
    return number;
}

char smallLetter(char letter)
{
    if (letter >= 'A' && letter <= 'Z') {
        return letter + ('a' - 'A');
    }
    return letter;
}

int sameText(const char first[], const char second[])
{
    int i = 0;
    while (first[i] != '\0' && second[i] != '\0') {
        if (smallLetter(first[i]) != smallLetter(second[i])) {
            return 0;
        }
        i++;
    }

    if (first[i] == second[i]) {
        return 1;
    }
    return 0;
}

int findTeam(const char name[])
{
    int i;
    for (i = 0; i < MAX_TEAMS; i++) {
        if (teams[i].used && sameText(teams[i].name, name)) {
            return i;
        }
    }
    return -1;
}

int findPlayer(int teamIndex, const char id[])
{
    int j;
    for (j = 0; j < teams[teamIndex].playerCount; j++) {
        if (sameText(teams[teamIndex].players[j].id, id)) {
            return j;
        }
    }
    return -1;
}

int findTeamByID(const char id[])
{
    int i;
    for (i = 0; i < MAX_TEAMS; i++) {
        if (teams[i].used && findPlayer(i, id) != -1) {
            return i;
        }
    }
    return -1;
}

void addPlayers(int i)
{
    while (teams[i].playerCount < MAX_PLAYERS) {
        int j = teams[i].playerCount;
        struct Player player = {"", "", 0};
        printf("\nPlayer %d of %d\n", j + 1, MAX_PLAYERS);
        if (readID(player.id) == 0) {
            return;
        }

        int owner = findTeamByID(player.id);
        if (owner != -1) {
            teams[i].strikes++;
            printf("Player is already registered in team '%s'!\n", teams[owner].name);
            printf("Warning strike %d/%d for team '%s'.\n",
                   teams[i].strikes, BAN_LIMIT, teams[i].name);
            if (teams[i].strikes >= BAN_LIMIT) {
                teams[i].banned = 1;
                printf("\nTEAM '%s' IS BANNED (%d duplicate ID attempts)!\n",
                       teams[i].name, BAN_LIMIT);
                return;
            }
            continue;
        }

        printf("Player Name (max 12): ");
        if (readName(player.name) == 0) {
            return;
        }

        printf("Role (1=IGL, 2=Fragger, 3=Support, 4=Sniper, 5=Flex): ");
        player.role = readNumber();
        if (player.role == -2) {
            return;
        }
        if (player.role < 1 || player.role > 5) {
            puts("Bad role, setting Flex.");
            player.role = 5;
        }
        teams[i].players[j] = player;
        teams[i].playerCount++;
    }
    printf("\nTeam '%s' registered with %d players!\n", teams[i].name, teams[i].playerCount);
}

void registerTeam(void)
{
    int i = 0;
    while (i < MAX_TEAMS && teams[i].used) {
        i++;
    }
    if (i == MAX_TEAMS) {
        printf("Max %d teams already registered!\n", MAX_TEAMS);
        return;
    }

    printf("\nRegistering Team #%d\n", i + 1);
    while (1) {
        printf("Team Name (max 12): ");
        if (readName(teams[i].name) == 0) {
            return;
        }
        if (findTeam(teams[i].name) != -1) {
            printf("Team name '%s' already exists! Pick another.\n", teams[i].name);
        } else {
            break;
        }
    }

    teams[i].number = i + 1;
    teams[i].used = 1;
    addPlayers(i);
}

void showTeam(struct Team team)
{
    int j;
    printf("\nTeam #%d: %s | Status: %s | Strikes: %d/%d\n",
           team.number, team.name, statusName[team.banned], team.strikes, BAN_LIMIT);
    printf("Players (%d/%d):\n", team.playerCount, MAX_PLAYERS);
    for (j = 0; j < team.playerCount; j++) {
        struct Player player = team.players[j];
        printf("  %d. [%s] %s - %s\n", j + 1, player.id, player.name, roleName[player.role]);
    }
}

void searchTeam(void)
{
    char name[NAME_SIZE];
    printf("Enter team name to search: ");
    if (readName(name) == 0) {
        return;
    }
    int i = findTeam(name);
    if (i == -1) {
        puts("Team not found.");
    } else {
        puts("\nTeam found (full roster):");
        showTeam(teams[i]);
    }
}

void searchPlayer(void)
{
    int i, j;
    char name[NAME_SIZE];
    int found = 0;
    printf("Enter player name to search: ");
    if (readName(name) == 0) {
        return;
    }

    for (i = 0; i < MAX_TEAMS; i++) {
        for (j = 0; j < teams[i].playerCount; j++) {
            if (sameText(teams[i].players[j].name, name)) {
                printf("\nMatch in '%s' (showing player + teammates):\n", teams[i].name);
                showTeam(teams[i]);
                found = 1;
                break;
            }
        }
    }
    if (found == 0) {
        printf("No player found with name '%s'.\n", name);
    }
}

void showAllTeams(void)
{
    int i;
    int teamCount = 0, totalPlayers = 0;
    puts("\nAll Teams:");
    for (i = 0; i < MAX_TEAMS; i++) {
        if (teams[i].used) {
            showTeam(teams[i]);
            teamCount++;
            totalPlayers += teams[i].playerCount;
        }
    }
    if (teamCount == 0) {
        puts("No teams registered yet.");
    } else {
        printf("\nTeams: %d | Total Players: %d\n", teamCount, totalPlayers);
    }
}

void changeRole(void)
{
    char id[ID_SIZE];
    if (readID(id) == 0) {
        return;
    }
    int i = findTeamByID(id);
    if (i == -1) {
        puts("Player ID not found.");
        return;
    }

    int j = findPlayer(i, id);
    struct Player player = teams[i].players[j];
    printf("Found %s in team %s (Current: %s)\n", player.name, teams[i].name, roleName[player.role]);
    printf("New role (1=IGL, 2=Fragger, 3=Support, 4=Sniper, 5=Flex): ");
    int role = readNumber();
    if (role == -2) {
        return;
    }
    if (role < 1 || role > 5) {
        puts("Invalid role.");
    } else {
        teams[i].players[j].role = role;
        puts("Role updated!");
    }
}

void changeTeamStatus(void)
{
    char name[NAME_SIZE];
    printf("Enter team name: ");
    if (readName(name) == 0) {
        return;
    }
    int i = findTeam(name);
    if (i == -1) {
        puts("Team not found.");
    } else if (teams[i].banned) {
        teams[i].banned = 0;
        teams[i].strikes = 0;
        printf("Team '%s' is now ACTIVE (strikes reset).\n", teams[i].name);
        if (teams[i].playerCount < MAX_PLAYERS) {
            puts("Finish registering the remaining players.");
            addPlayers(i);
        }
    } else {
        teams[i].banned = 1;
        printf("Team '%s' is now BANNED.\n", teams[i].name);
    }
}

void makeMatches(void)
{
    int i;

    int active[MAX_TEAMS];
    int count = 0, match = 1;
    for (i = 0; i < MAX_TEAMS; i++) {
        if (teams[i].used == 1 && teams[i].banned == 0 &&
            teams[i].playerCount == MAX_PLAYERS) {
            active[count] = i;
            count++;
        }
    }
    if (count < 2) {
        puts("Need at least 2 active teams for matches.");
        return;
    }

    printf("\nRound 1 Pairings (%d active teams)\n", count);
    for (i = 0; i + 1 < count; i += 2) {
        int first = active[i];
        int second = active[i + 1];
        printf("Match %d: %s  vs  %s\n", match, teams[first].name, teams[second].name);
        match++;
    }
    if (count % 2 == 1) {
        int last = active[count - 1];
        printf("BYE: %s (auto advance)\n", teams[last].name);
    }
}

void showStats(void)
{
    int i, j;
    int active = 0, banned = 0, totalPlayers = 0;
    int roles[6] = {0};

    for (i = 0; i < MAX_TEAMS; i++) {
        if (teams[i].used == 0) {
            continue;
        }
        if (teams[i].banned) {
            banned++;
        } else {
            active++;
        }
        totalPlayers += teams[i].playerCount;
        for (j = 0; j < teams[i].playerCount; j++) {
            int role = teams[i].players[j].role;
            roles[role]++;
        }
    }
    puts("\nStats");
    printf("Teams registered: %d / %d\n", active + banned, MAX_TEAMS);
    printf("Active: %d | Banned: %d\n", active, banned);
    printf("Total players: %d\n", totalPlayers);
    printf("Roles -> IGL:%d  Fragger:%d  Support:%d  Sniper:%d  Flex:%d\n",
           roles[1], roles[2], roles[3], roles[4], roles[5]);
}

int saveTeams(void)
{
    FILE *file = fopen(SAVE_FILE, "wb");
    if (file == NULL) {
        printf("Error opening %s for write.\n", SAVE_FILE);
        return 0;
    }

    int blocks = fwrite(teams, sizeof(teams), 1, file);
    int closed = fclose(file);
    if (blocks != 1 || closed != 0) {
        puts("Could not save all teams.");
        return 0;
    }
    printf("Saved to %s\n", SAVE_FILE);
    return 1;
}

int validTeam(struct Team team)
{
    int j;
    if (team.used == 0) {
        return team.playerCount == 0 && team.strikes == 0 && team.banned == 0;
    }
    if (team.used != 1 || team.banned < 0 || team.banned > 1 ||
        team.playerCount < 0 || team.playerCount > MAX_PLAYERS ||
        team.strikes < 0 || team.strikes > BAN_LIMIT) {
        return 0;
    }
    for (j = 0; j < team.playerCount; j++) {
        int role = team.players[j].role;
        if (role < 1 || role > 5) {
            return 0;
        }
    }
    return 1;
}

int loadTeams(void)
{
    int i, j;
    struct Team saved[MAX_TEAMS];
    FILE *file = fopen(SAVE_FILE, "rb");
    if (file == NULL) {
        return 0;
    }

    int blocks = fread(saved, sizeof(saved), 1, file);
    fclose(file);
    if (blocks != 1) {
        return -1;
    }

    for (i = 0; i < MAX_TEAMS; i++) {
        if (validTeam(saved[i]) == 0) {
            return -1;
        }
        saved[i].name[NAME_SIZE - 1] = '\0';
        for (j = 0; j < saved[i].playerCount; j++) {
            saved[i].players[j].name[NAME_SIZE - 1] = '\0';
            saved[i].players[j].id[ID_SIZE - 1] = '\0';
        }
    }
    for (i = 0; i < MAX_TEAMS; i++) {
        teams[i] = saved[i];
    }
    return 1;
}

void exportReport(void)
{
    int i, j;
    FILE *file = fopen(REPORT_FILE, "w");
    if (file == NULL) {
        printf("Cannot create %s\n", REPORT_FILE);
        return;
    }
    fprintf(file, "ESPORTS TOURNAMENT ROSTER\n\n");
    for (i = 0; i < MAX_TEAMS; i++) {
        struct Team team = teams[i];
        if (team.used == 0) {
            continue;
        }
        fprintf(file, "Team #%d: %s (%s, Strikes: %d/%d)\n",
                team.number, team.name, statusName[team.banned], team.strikes, BAN_LIMIT);
        for (j = 0; j < team.playerCount; j++) {
            struct Player player = team.players[j];
            fprintf(file, "  - %s | %s | %s\n", player.id, player.name, roleName[player.role]);
        }
        fprintf(file, "\n");
    }
    int error = ferror(file);
    if (fclose(file) != 0 || error) {
        puts("Could not finish the report.");
    } else {
        printf("Exported to %s\n", REPORT_FILE);
    }
}

void showMenu(void)
{
    puts("\nMAIN MENU");
    puts("1. Register Team (5 Players)");
    puts("2. Search Team by Name (Full Squad)");
    puts("3. Search Player by Name (Player + Teammates)");
    puts("4. Show All Teams");
    puts("5. Edit Player Role");
    puts("6. Ban / Unban Team");
    puts("7. Round 1 Match Pairings");
    puts("8. Tournament Stats & Roles");
    puts("9. Save Binary File");
    puts("10. Load Binary File");
    puts("11. Export Text Report");
    puts("0. Save & Exit");
}

int main()
{
    puts("ESPORTS REGISTRATION SYSTEM (PF)");
    printf("%d Teams Max | %d Players/Team | %d Strikes Ban\n\n",
           MAX_TEAMS, MAX_PLAYERS, BAN_LIMIT);

    int result = loadTeams();
    if (result == 1) {
        printf("Loaded saved data from %s\n", SAVE_FILE);
    } else if (result == 0) {
        puts("No save file opened. Starting empty. If you expected saved teams, check the file before saving.");
    } else {
        printf("Cannot read %s. Check the file or move it before restarting.\n", SAVE_FILE);
        return 1;
    }

    int choice = -1;
    while (choice != 0) {
        showMenu();
        printf("Choice: ");
        choice = readNumber();
        if (choice == -2) {
            break;
        }

        switch (choice) {
            case 1: registerTeam(); break;
            case 2: searchTeam(); break;
            case 3: searchPlayer(); break;
            case 4: showAllTeams(); break;
            case 5: changeRole(); break;
            case 6: changeTeamStatus(); break;
            case 7: makeMatches(); break;
            case 8: showStats(); break;
            case 9: saveTeams(); break;
            case 10:
                if (loadTeams() == 1) {
                    puts("Reloaded successfully.");
                } else {
                    puts("Could not load file.");
                }
                break;
            case 11: exportReport(); break;
            case 0:
                if (saveTeams()) {
                    printf("Saved and exiting...\n");
                } else {
                    choice = -1;
                }
                break;
            case -1: puts("Enter a valid number!"); break;
            default: puts("Wrong option, try again.");
        }
        if (choice != 0) {
            printf("\nPress Enter to continue...");
            clearLine();
        }
    }
    return 0;
}
