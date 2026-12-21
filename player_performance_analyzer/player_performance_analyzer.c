
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <limits.h>
#include <ctype.h>
#include <math.h>

#include "Players_data.h"

#define MAX_TEAMS 10
#define MIN_PLAYER_IN_TEAM 11
#define MAX_PLAYER_IN_TEAM 50
#define MAX_NAME_LENGTH 50
#define MAX_TOTAL_PLAYER 500


typedef struct Player {
    int playerId;
    char name[MAX_NAME_LENGTH + 1];
    char teamName[MAX_NAME_LENGTH + 1];
    char role[20];

    int totalRuns;
    float battingAverage;
    float strikeRate;
    int wickets;
    float economyRate;

    float performanceIndex;
    struct Player *next;
} PlayerRecord;

typedef struct Team {
    int teamId;
    char name[MAX_NAME_LENGTH + 1];

    int totalPlayers;
    int battingPlayerCount;
    float averageBattingStrikeRate;
} teamRecord;

typedef struct PlayerIndexNode {
    PlayerRecord *player;
    struct PlayerIndexNode *next;
} PlayerIndexNode;

typedef struct {
    int teamIndex;
    PlayerIndexNode *current;
} HeapNode;

PlayerRecord *playerHead = NULL;
PlayerRecord *playerTail = NULL;

PlayerIndexNode *topKIndex[MAX_TEAMS][3] = {NULL};

teamRecord teamRecords[MAX_TEAMS];

int currPlayerCount = 0;
int currentTeamCount = 0;


void displayPlayerHeader(int showTeam)
{
    printf("\n");

    printf("%-6s %-22s ", "ID", "Player Name");

    if (showTeam == 1)
    {
        printf("%-18s ", "Team");
    }

    printf("%-13s %-10s %-10s %-10s %-9s %-10s %-10s\n",
           "Role", "Runs", "Average", "StrikeRate",
           "Wickets", "Economy", "Perf.Index");

    printf("====================================================================================================================\n");
}


void displayPlayerRow(PlayerRecord p, int showTeam)
{
    printf("%-6d %-22s ", p.playerId, p.name);

    if (showTeam == 1)
    {
        printf("%-18s ", p.teamName);
    }

    printf("%-13s %-10d %-10.2f %-10.2f %-9d %-10.2f %-10.2f\n",
           p.role,
           p.totalRuns,
           p.battingAverage,
           p.strikeRate,
           p.wickets,
           p.economyRate,
           p.performanceIndex);
}


// input functions

void readLine(char input[], int size, const char prompt[]) {
    int length;
    int ch;

    while (1) {
        printf("%s", prompt);

        if (fgets(input, size, stdin) == NULL) {
            printf("\nInput ended. Exiting program.\n");
            exit(EXIT_SUCCESS);
        }

        length = strlen(input);

        if (length > 0 && input[length - 1] == '\n') {
            input[length - 1] = '\0';
            return;
        }

        if (feof(stdin)) {
            return;
        }

        while ((ch = getchar()) != '\n' && ch != EOF) {
        }

        printf("Input is too long. Try again.\n");
    }
}


int readIntegerInput() {
    char input[100];
    char *endPointer;
    long value;

    while (1) {
        if (fgets(input, sizeof(input), stdin) == NULL) {
            printf("\nInput ended. Exiting program.\n");
            exit(EXIT_SUCCESS);
        }

        errno = 0;
        value = strtol(input, &endPointer, 10);

        if (endPointer == input || errno == ERANGE) {
            printf("Invalid input! Enter an integer: ");
            continue;
        }

        while (isspace((unsigned char)*endPointer)) {
            endPointer++;
        }

        if (*endPointer != '\0') {
            printf("Extra characters are not allowed. Try again: ");
            continue;
        }

        if (value < INT_MIN || value > INT_MAX) {
            printf("Number out of range. Try again: ");
            continue;
        }

        return (int)value;
    }
}


float readFloatInput() {
    char input[100];
    char *endPointer;
    float value;

    while (1) {
        if (fgets(input, sizeof(input), stdin) == NULL) {
            printf("\nInput ended. Exiting program.\n");
            exit(EXIT_SUCCESS);
        }

        errno = 0;
        value = strtof(input, &endPointer);

        if (endPointer == input || errno == ERANGE || !isfinite(value)) {
            printf("Invalid number! Try again: ");
            continue;
        }

        while (isspace((unsigned char)*endPointer)) {
            endPointer++;
        }

        if (*endPointer != '\0') {
            printf("Extra characters are not allowed. Try again: ");
            continue;
        }

        if (value < 0) {
            printf("Negative values are not allowed. Try again: ");
            continue;
        }

        return value;
    }
}

// performance calculation

float calculatePerformanceIndex(PlayerRecord p) {
    float index = 0;

    if (strcmp(p.role, "Batsman") == 0) {
        index = (p.battingAverage * p.strikeRate) / 100;
    }
    else if (strcmp(p.role, "Bowler") == 0) {
        index = (p.wickets * 2) + (100 - p.economyRate);
    }
    else if (strcmp(p.role, "All-rounder") == 0) {
        index = ((p.battingAverage * p.strikeRate) / 100)
                + (p.wickets * 2);
    }

    return index;
}


int getRoleIndex(const char role[])
{
    if (strcmp(role, "Batsman") == 0)
    {
        return 0;
    }
    else if (strcmp(role, "Bowler") == 0)
    {
        return 1;
    }
    else if (strcmp(role, "All-rounder") == 0)
    {
        return 2;
    }

    return -1;
}


int insertIntoTopKIndex(PlayerRecord *player, int teamIndex)
{
    int roleIndex;
    PlayerIndexNode *newNode;
    PlayerIndexNode *temp;

    roleIndex = getRoleIndex(player->role);

    if (roleIndex == -1 || teamIndex < 0 || teamIndex >= MAX_TEAMS)
    {
        return 0;
    }

    newNode = (PlayerIndexNode *)malloc(sizeof(PlayerIndexNode));

    if (newNode == NULL)
    {
        return 0;
    }

    newNode->player = player;
    newNode->next = NULL;

    

    if (topKIndex[teamIndex][roleIndex] == NULL ||
        topKIndex[teamIndex][roleIndex]->player->performanceIndex
        < player->performanceIndex)
    {
        newNode->next = topKIndex[teamIndex][roleIndex];
        topKIndex[teamIndex][roleIndex] = newNode;
    }
    else
    {
        temp = topKIndex[teamIndex][roleIndex];

        while (temp->next != NULL &&
               temp->next->player->performanceIndex >=
               player->performanceIndex)
        {
            temp = temp->next;
        }

        newNode->next = temp->next;
        temp->next = newNode;
    }

    return 1;
}



// initilize structure data

int initializeData()
{
    int i, j;
    float strikeRateSum[MAX_TEAMS] = {0};

    if (teamCount < 1 || teamCount > MAX_TEAMS)
    {
        printf("Invalid number of teams in dataset!\n");
        return 0;
    }

    if (playerCount < 0 || playerCount > MAX_TOTAL_PLAYER)
    {
        printf("Invalid number of players in dataset!\n");
        return 0;
    }

    currentTeamCount = teamCount;
    currPlayerCount = 0;

    playerHead = NULL;
    playerTail = NULL;

    for (i = 0; i < MAX_TEAMS; i++)
    {
        for (j = 0; j < 3; j++)
        {
            topKIndex[i][j] = NULL;
        }
    }

    for (i = 0; i < currentTeamCount; i++)
    {
        teamRecords[i].teamId = i + 1;
        strcpy(teamRecords[i].name, teams[i]);

        teamRecords[i].totalPlayers = 0;
        teamRecords[i].battingPlayerCount = 0;
        teamRecords[i].averageBattingStrikeRate = 0;
    }

    for (i = 0; i < playerCount; i++)
    {
        int teamIndex = -1;

        for (j = 0; j < currentTeamCount; j++)
        {
            if (strcmp(players[i].team, teamRecords[j].name) == 0)
            {
                teamIndex = j;
                break;
            }
        }

        if (teamIndex == -1)
        {
            printf("Unknown team for player ID %d!\n", players[i].id);
            return 0;
        }

        if (teamRecords[teamIndex].totalPlayers >= MAX_PLAYER_IN_TEAM)
        {
            printf("Maximum team capacity exceeded!\n");
            return 0;
        }

        PlayerRecord *newNode = malloc(sizeof(PlayerRecord));

        if (newNode == NULL)
        {
            printf("Memory allocation failed!\n");
            return 0;
        }

        newNode->playerId = players[i].id;

        strcpy(newNode->name, players[i].name);
        strcpy(newNode->teamName, players[i].team);
        strcpy(newNode->role, players[i].role);

        newNode->totalRuns = players[i].totalRuns;
        newNode->battingAverage = players[i].battingAverage;
        newNode->strikeRate = players[i].strikeRate;
        newNode->wickets = players[i].wickets;
        newNode->economyRate = players[i].economyRate;

        newNode->performanceIndex =
            calculatePerformanceIndex(*newNode);

        newNode->next = NULL;

        if (insertIntoTopKIndex(newNode, teamIndex) == 0)
        {
            printf("Failed to allocate memory for player index!\n");
            free(newNode);
            return 0;
        }

        if (playerHead == NULL)
        {
            playerHead = newNode;
            playerTail = newNode;
        }
        else
        {
            playerTail->next = newNode;
            playerTail = newNode;
        }

        teamRecords[teamIndex].totalPlayers++;

        if (strcmp(newNode->role, "Batsman") == 0 ||
            strcmp(newNode->role, "All-rounder") == 0)
        {
            strikeRateSum[teamIndex] += newNode->strikeRate;
            teamRecords[teamIndex].battingPlayerCount++;
        }

        currPlayerCount++;
    }

   
    for (i = 0; i < currentTeamCount; i++)
    {
        if (teamRecords[i].battingPlayerCount > 0)
        {
            teamRecords[i].averageBattingStrikeRate =
                strikeRateSum[i] /
                teamRecords[i].battingPlayerCount;
        }
    }

    return 1;
}



//  menu

void displayMenu() {

    printf("\n==============================================================\n");
    printf("1. Add Player to Team\n");
    printf("2. Display Players of a Specific Team\n");
    printf("3. Display Teams by Average Batting Strike Rate\n");
    printf("4. Display Top K Players of a Specific Team by Role\n");
    printf("5. Display all Players of specific role Across All Teams by performance index\n");
    printf("6. Exit\n");
    printf("==============================================================\n");

    printf("Enter your choice: ");
}



// search team by id
int findTeamById(int teamId) {

    int left = 0;
    int right = currentTeamCount - 1;

    while (left <= right) {

        int mid = left + (right - left) / 2;

        if (teamRecords[mid].teamId == teamId) {
            return mid;
        }
        else if (teamRecords[mid].teamId < teamId) {
            left = mid + 1;
        }
        else {
            right = mid - 1;
        }
    }

    return -1;
}


int getAvailableTeamIndex() {

    int teamId;
    int teamIndex;

    while (1) {

        printf("\nEnter Team ID (1-%d): ", currentTeamCount);
        teamId = readIntegerInput();

        teamIndex = findTeamById(teamId);

        if (teamIndex == -1) {
            printf("Invalid Team ID! Try again.\n");
            continue;
        }

        if (teamRecords[teamIndex].totalPlayers >= MAX_PLAYER_IN_TEAM) {
            printf("This team already has maximum 50 players.\n");
            continue;
        }

        printf("Selected Team: %s\n", teamRecords[teamIndex].name);

        return teamIndex;
    }
}



int getUniquePlayerId()
{
    int playerId;
    int duplicate;
    PlayerRecord *temp;

    while (1)
    {
        printf("\nEnter Player ID (1-1000): ");
        playerId = readIntegerInput();

        if (playerId < 1 || playerId > 1000)
        {
            printf("Invalid Player ID! Enter ID between 1 and 1000.\n");
            continue;
        }

        duplicate = 0;
        temp = playerHead;

        while (temp != NULL)
        {
            if (temp->playerId == playerId)
            {
                duplicate = 1;
                break;
            }

            temp = temp->next;
        }

        if (duplicate)
        {
            printf("Player ID already exists! Enter another ID.\n");
            continue;
        }

        return playerId;
    }
}



void getPlayerName(char name[]) {

    while (1) {

        readLine(name, MAX_NAME_LENGTH + 2, "\nEnter Player Name: ");

        if (strlen(name) == 0) {
            printf("Name cannot be empty!\n");
            continue;
        }

        if (strlen(name) > MAX_NAME_LENGTH) {
            printf("Name must not exceed 50 characters.\n");
            continue;
        }

        return;
    }
}


void getPlayerRole(char role[]) {

    char input[100];

    while (1) {

        printf("\nSelect Player Role:\n");
        printf("1. Batsman\n");
        printf("2. Bowler\n");
        printf("3. All-rounder\n");

        readLine(input, sizeof(input), "Enter your choice: ");

        if (strcmp(input, "1") == 0 ||
            strcmp(input, "Batsman") == 0 ||
            strcmp(input, "batsman") == 0) {

            strcpy(role, "Batsman");
            return;
        }

        if (strcmp(input, "2") == 0 ||
            strcmp(input, "Bowler") == 0 ||
            strcmp(input, "bowler") == 0) {

            strcpy(role, "Bowler");
            return;
        }

        if (strcmp(input, "3") == 0 ||
            strcmp(input, "All-rounder") == 0 ||
            strcmp(input, "all-rounder") == 0) {

            strcpy(role, "All-rounder");
            return;
        }

        printf("Invalid role! Please select 1, 2, or 3.\n");
    }
}


void getBattingDetails(PlayerRecord *player) {

    while (1) {

        printf("\nEnter Total Runs: ");
        player->totalRuns = readIntegerInput();

        if (player->totalRuns < 0) {
            printf("Runs cannot be negative!\n");
            continue;
        }

        break;
    }

    printf("Enter Batting Average: ");
    player->battingAverage = readFloatInput();

    printf("Enter Strike Rate: ");
    player->strikeRate = readFloatInput();
}


void getBowlingDetails(PlayerRecord *player) {

    while (1) {

        printf("\nEnter Wickets: ");
        player->wickets = readIntegerInput();

        if (player->wickets < 0) {
            printf("Wickets cannot be negative!\n");
            continue;
        }

        break;
    }

    printf("Enter Economy Rate: ");
    player->economyRate = readFloatInput();
}


// add player
void addPlayerToTeam()
{
    PlayerRecord newPlayer;
    PlayerRecord *newNode;
    int teamIndex;

    if (currPlayerCount >= MAX_TOTAL_PLAYER)
    {
        printf("\nPlayer storage is full!\n");
        return;
    }

    teamIndex = getAvailableTeamIndex();

    newPlayer.playerId = getUniquePlayerId();

    getPlayerName(newPlayer.name);
    getPlayerRole(newPlayer.role);

    getBattingDetails(&newPlayer);
    getBowlingDetails(&newPlayer);

    strcpy(newPlayer.teamName, teamRecords[teamIndex].name);

    newPlayer.performanceIndex =
        calculatePerformanceIndex(newPlayer);

    newNode = (PlayerRecord *)malloc(sizeof(PlayerRecord));

    if (newNode == NULL)
    {
        printf("\nMemory allocation failed! Player not added.\n");
        return;
    }

    *newNode = newPlayer;
    newNode->next = NULL;

    if (insertIntoTopKIndex(newNode, teamIndex) == 0)
    {
        printf("\nIndex memory allocation failed! Player not added.\n");
        free(newNode);
        return;
    }

    if (playerHead == NULL)
    {
        playerHead = newNode;
        playerTail = newNode;
    }
    else
    {
        playerTail->next = newNode;
        playerTail = newNode;
    }

    currPlayerCount++;

    teamRecords[teamIndex].totalPlayers++;

    if (strcmp(newPlayer.role, "Batsman") == 0 ||
        strcmp(newPlayer.role, "All-rounder") == 0)
    {
        int oldCount = teamRecords[teamIndex].battingPlayerCount;

        float oldSum =
            teamRecords[teamIndex].averageBattingStrikeRate * oldCount;

        teamRecords[teamIndex].battingPlayerCount++;

        teamRecords[teamIndex].averageBattingStrikeRate =
            (oldSum + newPlayer.strikeRate) /
            teamRecords[teamIndex].battingPlayerCount;
    }

    printf("\nPlayer added successfully!\n");
    printf("Player ID: %d\n", newPlayer.playerId);
    printf("Player Name: %s\n", newPlayer.name);
    printf("Team: %s\n", newPlayer.teamName);
    printf("Performance Index: %.2f\n", newPlayer.performanceIndex);
}


void displayTeamPlayers()
{
    int teamId;
    int teamIndex;
    int displayedCount = 0;

    PlayerRecord *temp;

    while (1)
    {
        printf("\nEnter Team ID: ");
        teamId = readIntegerInput();

        teamIndex = findTeamById(teamId);

        if (teamIndex == -1)
        {
            printf("Invalid Team ID! Try again.\n");
            continue;
        }

        break;
    }

    printf("\nPlayers of Team %s:\n",
           teamRecords[teamIndex].name);

    displayPlayerHeader(0);

    temp = playerHead;

    while (temp != NULL)
    {
        if (strcmp(temp->teamName,
                   teamRecords[teamIndex].name) == 0)
        {
            displayPlayerRow(*temp, 0);
            displayedCount++;
        }

        temp = temp->next;
    }

    printf("=======================================================================================\n");

    printf("Total Players: %d\n", displayedCount);

    printf("Average Batting Strike Rate: %.2f\n",
           teamRecords[teamIndex].averageBattingStrikeRate);
}



// sort teams
void displaySortedTeams() {

    teamRecord sortedTeams[MAX_TEAMS];
    teamRecord temp;

    int i, j;

    for (i = 0; i < currentTeamCount; i++) {
        sortedTeams[i] = teamRecords[i];
    }

    for (i = 0; i < currentTeamCount - 1; i++) {

        for (j = 0; j < currentTeamCount - i - 1; j++) {

            if (sortedTeams[j].averageBattingStrikeRate <
                sortedTeams[j + 1].averageBattingStrikeRate) {

                temp = sortedTeams[j];
                sortedTeams[j] = sortedTeams[j + 1];
                sortedTeams[j + 1] = temp;
            }
        }
    }

    printf("\nTeams Sorted by Average Batting Strike Rate\n");

    printf("===============================================================\n");
    printf("%-6s %-22s %-15s %-15s\n",
           "ID", "Team Name", "Avg Bat SR", "Total Players");
    printf("===============================================================\n");

    for (i = 0; i < currentTeamCount; i++) {

        printf("%-6d %-22s %-15.2f %-15d\n",
               sortedTeams[i].teamId,
               sortedTeams[i].name,
               sortedTeams[i].averageBattingStrikeRate,
               sortedTeams[i].totalPlayers);
    }

    printf("===============================================================\n");
}


// display the top K players

void displayTopKPlayers()
{
    int teamId;
    int teamIndex;
    int k;
    int roleIndex;
    int count = 0;

    char role[20];

    PlayerIndexNode *temp;

    while (1)
    {
        printf("\nEnter Team ID: ");
        teamId = readIntegerInput();

        teamIndex = findTeamById(teamId);

        if (teamIndex == -1)
        {
            printf("Invalid Team ID! Try again.\n");
            continue;
        }

        break;
    }

    getPlayerRole(role);

    roleIndex = getRoleIndex(role);

    if (roleIndex == -1)
    {
        printf("Invalid role!\n");
        return;
    }

    while (1)
    {
        printf("Enter K (Top K Players): ");
        k = readIntegerInput();

        if (k <= 0)
        {
            printf("K must be greater than 0.\n");
            continue;
        }

        break;
    }
    temp = topKIndex[teamIndex][roleIndex];

    if (temp == NULL)
    {
        printf("\nNo players found for this role!\n");
        return;
    }

    printf("\nTop %d %s of Team %s:\n",
           k, role, teamRecords[teamIndex].name);

    displayPlayerHeader(0);

    while (temp != NULL && count < k)
    {
        displayPlayerRow(*(temp->player), 0);

        temp = temp->next;
        count++;
    }

    printf("=======================================================================================\n");
}



// heap concept

void heapPush(HeapNode heap[], int *size, HeapNode node)
{
    int i = (*size)++;

    while (i > 0)
    {
        int parent = (i - 1) / 2;

        if (heap[parent].current->player->performanceIndex >=
            node.current->player->performanceIndex)
        {
            break;
        }

        heap[i] = heap[parent];
        i = parent;
    }

    heap[i] = node;
}


HeapNode heapPop(HeapNode heap[], int *size)
{
    HeapNode result = heap[0];
    HeapNode last = heap[--(*size)];

    int i = 0;

    while (2 * i + 1 < *size)
    {
        int child = 2 * i + 1;

        if (child + 1 < *size &&
            heap[child + 1].current->player->performanceIndex >
            heap[child].current->player->performanceIndex)
        {
            child++;
        }

        if (last.current->player->performanceIndex >=
            heap[child].current->player->performanceIndex)
        {
            break;
        }

        heap[i] = heap[child];
        i = child;
    }

    if (*size > 0)
    {
        heap[i] = last;
    }

    return result;
}


// display all the players

void displayAllPlayersByRole()
{
    HeapNode heap[MAX_TEAMS];

    int heapSize = 0;
    int roleIndex;
    int i;

    char role[20];

    getPlayerRole(role);

    roleIndex = getRoleIndex(role);

    if (roleIndex == -1)
    {
        printf("\nInvalid role!\n");
        return;
    }

    for (i = 0; i < currentTeamCount; i++)
    {
        if (topKIndex[i][roleIndex] != NULL)
        {
            HeapNode node;

            node.teamIndex = i;
            node.current = topKIndex[i][roleIndex];

            heapPush(heap, &heapSize, node);
        }
    }

    if (heapSize == 0)
    {
        printf("\nNo players found for this role!\n");
        return;
    }

    printf("\n%s of All Teams:\n", role);

    displayPlayerHeader(1);

    while (heapSize > 0)
    {
        HeapNode current = heapPop(heap, &heapSize);

        displayPlayerRow(*(current.current->player), 1);

        /* Move to the next player of the same team */
        current.current = current.current->next;

        if (current.current != NULL)
        {
            heapPush(heap, &heapSize, current);
        }
    }

    printf("===============================================================================================\n");
}


void freeMemory()
{
    int i, j;

    PlayerIndexNode *indexTemp;
    PlayerIndexNode *indexNext;

    PlayerRecord *playerTemp;
    PlayerRecord *playerNext;

    for (i = 0; i < MAX_TEAMS; i++)
    {
        for (j = 0; j < 3; j++)
        {
            indexTemp = topKIndex[i][j];

            while (indexTemp != NULL)
            {
                indexNext = indexTemp->next;

                free(indexTemp);

                indexTemp = indexNext;
            }

            topKIndex[i][j] = NULL;
        }
    }

    playerTemp = playerHead;

    while (playerTemp != NULL)
    {
        playerNext = playerTemp->next;

        free(playerTemp);

        playerTemp = playerNext;
    }

    playerHead = NULL;
    playerTail = NULL;
}


int main() {

    int choice;

    printf("========================================\n");
    printf("  ICC ODI PLAYER PERFORMANCE ANALYZER\n");
    printf("========================================\n");

    if (!initializeData()) {
        printf("Data initialization failed. Program terminated.\n");
        freeMemory();
        return 1;
    }

    printf("\nData initialized successfully!\n");
    printf("Total Teams: %d\n", currentTeamCount);
    printf("Total Players: %d\n", currPlayerCount);

    while (1) {

        displayMenu();

        choice = readIntegerInput();

        printf("\nYour choice: %d\n", choice);

        switch (choice) {

            case 1:
                addPlayerToTeam();
                break;

            case 2:
                displayTeamPlayers();
                break;

            case 3:
                displaySortedTeams();
                break;

            case 4:
                displayTopKPlayers();
                break;

            case 5:
                displayAllPlayersByRole();
                break;

            case 6:
                printf("\nExiting Program. Thank You!\n");
                freeMemory();
                return 0;

            default:
                printf("\nInvalid choice! Please enter a number between 1 and 6.\n");
        }
    }

    return 0;
}
