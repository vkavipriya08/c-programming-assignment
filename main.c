
/*
 * Project Title: Calendar & Recurring Event Conflict Engine
 *
 * Description:
 * This program displays monthly calendars, allows users to
 * add and store recurring events, view saved events, and
 * detect scheduling conflicts between events.
 *
 * File Handling:
 * Events are permanently stored in Event.txt so that
 * previously entered events can be accessed later.
 *
 * Language: C
 */
#include <stdio.h>
#include <stdlib.h>  //Header files
#include <string.h>

#define MAX_EVENTS 100  //constants and global variables
#define MAX_NAME 50
#define FILE_NAME "Event.txt" //filename for storing events

typedef struct
{
    int year, month, day;   //struct to store date information
} Date;

typedef struct
{
    char name[MAX_NAME];
    char frequency; //struct to store event information
    Date start, end; 
    int hour, minute;
    int duration;
} Event;

Event events[MAX_EVENTS];
int eventCount = 0; //global variable to keep track of the number of events

char *monthNames[] = {
    "", "January", "February", "March", "April",
    "May", "June", "July", "August", "September", //month names array
    "October", "November", "December"
};

char *weekNames[] = {
    "Sunday", "Monday", "Tuesday", "Wednesday", //week names array
    "Thursday", "Friday", "Saturday"
};

/* Check whether a year is a leap year */

int isLeapYear(int year)
{
    return (year % 400 == 0 ||
           (year % 4 == 0 && year % 100 != 0));
}

/* Return number of days in a month */

int daysInMonth(int month, int year)
{
    int days[] = {
        0, 31, 28, 31, 30, 31,
        30, 31, 31, 30, 31, 30, 31
    };

    if (month < 1 || month > 12)
        return 0;

    if (month == 2 && isLeapYear(year))
        return 29;

    return days[month];
}

/* Validate a date */

int validDate(Date d)
{
    if (d.year < 1 || d.month < 1 || d.month > 12)
        return 0;

    if (d.day < 1 || d.day > daysInMonth(d.month, d.year))
        return 0;

    return 1;
}

/* Convert a Gregorian date into a day number */

long long dateToDays(Date d)
{
    int y = d.year;
    int m = d.month;

    y -= (m <= 2);

    int era = (y >= 0 ? y : y - 399) / 400;
    unsigned int yoe = y - era * 400;

    unsigned int doy =
        (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5
        + d.day - 1;

    unsigned int doe =
        yoe * 365 + yoe / 4 - yoe / 100 + doy;

    return (long long)era * 146097 + doe;
}

/* Convert day number back into a date */

Date daysToDate(long long z)
{
    Date d;

    long long era = z / 146097;
    unsigned int doe = z - era * 146097;

    unsigned int yoe =
        (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;

    int y = (int)yoe + (int)era * 400;

    unsigned int doy =
        doe - (365 * yoe + yoe / 4 - yoe / 100);

    unsigned int mp = (5 * doy + 2) / 153;

    d.day = doy - (153 * mp + 2) / 5 + 1;
    d.month = mp + (mp < 10 ? 3 : -9);

    y += (d.month <= 2);
    d.year = y;

    return d;
}

/* Zeller's Congruence */

int getWeekday(Date d)
{
    int q = d.day;
    int m = d.month;
    int y = d.year;

    if (m <= 2)
    {
        m += 12;
        y--;
    }

    int k = y % 100;
    int j = y / 100;

    int h = (q + (13 * (m + 1)) / 5 +
             k + k / 4 + j / 4 + 5 * j) % 7;

    return (h + 6) % 7;
}

/* Display monthly calendar */

void displayCalendar()
{
    int year, month;

    printf("\nEnter year: ");
    scanf("%d", &year);

    printf("Enter month (1-12): ");
    scanf("%d", &month);

    if (year < 1 || month < 1 || month > 12)
    {
        printf("Invalid year or month!\n");
        return;
    }

    Date first = {year, month, 1};

    int startDay = getWeekday(first);
    int totalDays = daysInMonth(month, year);

    printf("\n      %s %d\n", monthNames[month], year);

    printf("Sun Mon Tue Wed Thu Fri Sat\n");

    for (int i = 0; i < startDay; i++)
        printf("    ");

    for (int day = 1; day <= totalDays; day++)
    {
        printf("%3d ", day);

        if ((startDay + day) % 7 == 0)
            printf("\n");
    }

    printf("\n");
}

/* Read events from file */

void loadEvents()
{
    FILE *fp = fopen(FILE_NAME, "r");

    eventCount = 0;

    if (fp == NULL)
        return;

    char line[200];

    while (fgets(line, sizeof(line), fp) != NULL &&
           eventCount < MAX_EVENTS)
    {
        Event e;

        int result = sscanf(
            line,
            "%49[^|]| %c|%d-%d-%d|%d-%d-%d|%d:%d|%d",
            e.name,
            &e.frequency,
            &e.start.year, &e.start.month, &e.start.day,
            &e.end.year, &e.end.month, &e.end.day,
            &e.hour, &e.minute, &e.duration
        );

        if (result != 11)
            continue;

        if (strlen(e.name) == 0)
            continue;

        if (e.frequency >= 'a' && e.frequency <= 'z')
            e.frequency -= 32;

        if ((e.frequency != 'D' &&
             e.frequency != 'W' &&
             e.frequency != 'M') ||
            !validDate(e.start) ||
            !validDate(e.end) ||
            dateToDays(e.start) > dateToDays(e.end) ||
            e.hour < 0 || e.hour > 23 ||
            e.minute < 0 || e.minute > 59 ||
            e.duration < 1 || e.duration > 1440 ||
            e.hour * 60 + e.minute + e.duration > 1440)
        {
            continue;
        }

        events[eventCount++] = e;
    }

    fclose(fp);
}
/* Add a recurring event */
void addEvent()
{
    if (eventCount >= MAX_EVENTS)
    {
        printf("Event limit reached!\n");
        return;
    }

    Event e;

    printf("\nEnter event name: ");
    scanf(" %49[^\n]", e.name);

    printf("Recurrence (D = Daily, W = Weekly, M = Monthly): ");
    scanf(" %c", &e.frequency);

    if (e.frequency >= 'a' && e.frequency <= 'z')
        e.frequency -= 32;

    if (e.frequency != 'D' &&
        e.frequency != 'W' &&
        e.frequency != 'M')
    {
        printf("Invalid recurrence type!\n");
        return;
    }

    printf("Enter start date (YYYY MM DD): ");
    scanf("%d %d %d",
          &e.start.year, &e.start.month, &e.start.day);

    printf("Enter end date (YYYY MM DD): ");
    scanf("%d %d %d",
          &e.end.year, &e.end.month, &e.end.day);

    printf("Enter event time (HH MM): ");
    scanf("%d %d", &e.hour, &e.minute);

    printf("Enter duration in minutes: ");
    scanf("%d", &e.duration);

    if (!validDate(e.start) ||
        !validDate(e.end) ||
        dateToDays(e.start) > dateToDays(e.end) ||
        e.hour < 0 || e.hour > 23 ||
        e.minute < 0 || e.minute > 59 ||
        e.duration < 1 || e.duration > 1440 ||
        e.hour * 60 + e.minute + e.duration > 1440)
    {
        printf("Invalid event details! Event must end by 24:00.\n");
        return;
    }

    FILE *fp = fopen(FILE_NAME, "a");

    if (fp == NULL)
    {
        printf("Unable to open event file!\n");
        return;
    }

    fprintf(fp, "%s|%c|%04d-%02d-%02d|%04d-%02d-%02d|%02d:%02d|%d\n",
            e.name, e.frequency,
            e.start.year, e.start.month, e.start.day,
            e.end.year, e.end.month, e.end.day,
            e.hour, e.minute, e.duration);

    fclose(fp);

    events[eventCount++] = e;

    printf("\nEvent added successfully!\n");
}


/* Check whether an event occurs on a particular date */

int occursOn(Event e, Date d)
{
    long long start = dateToDays(e.start);
    long long current = dateToDays(d);
    long long difference = current - start;

    if (difference < 0 || current > dateToDays(e.end))
        return 0;

    if (e.frequency == 'D')
        return 1;

    if (e.frequency == 'W')
        return difference % 7 == 0;

    if (e.frequency == 'M'){
        int lastday= daysInMonth(d.month, d.year);
        int targetday= e.start.day>lastday? lastday:e.start.day;
        return d.day == targetday;}
    return 0;
}

/* Display all saved events */

void displayEvents()
{
    loadEvents();

    if (eventCount == 0)
    {
        printf("\nNo events found.\n");
        return;
    }

    printf("\n========== SAVED EVENTS ==========\n");

    for (int i = 0; i < eventCount; i++)
    {
        Event e = events[i];

        printf("\nEvent: %s\n", e.name);

        printf("Frequency: %s\n",
               e.frequency == 'D' ? "Daily" :
               e.frequency == 'W' ? "Weekly" : "Monthly");

        printf("Start: %04d-%02d-%02d\n",
               e.start.year, e.start.month, e.start.day);

        printf("End: %04d-%02d-%02d\n",
               e.end.year, e.end.month, e.end.day);

        printf("Time: %02d:%02d\n", e.hour, e.minute);
        printf("Duration: %d minutes\n", e.duration);
    }
}

/* Check conflicts between recurring events */
void detectConflicts()
{
    Date from, to;

    loadEvents();

    if (eventCount < 2)
    {
        printf("\nAt least two events are needed to check conflicts.\n");
        return;
    }

    printf("\nEnter range start (YYYY MM DD): ");
    scanf("%d %d %d", &from.year, &from.month, &from.day);

    printf("Enter range end (YYYY MM DD): ");
    scanf("%d %d %d", &to.year, &to.month, &to.day);

    if (!validDate(from) || !validDate(to) ||
        dateToDays(from) > dateToDays(to))
    {
        printf("Invalid date range!\n");
        return;
    }

    long long firstDay = dateToDays(from);
    long long lastDay = dateToDays(to);

    int totalConflicts = 0;

    printf("\n========== CONFLICT REPORT ==========\n");

    for (int i = 0; i < eventCount; i++)
    {
        for (int j = i + 1; j < eventCount; j++)
        {
            int count = 0;

            long long firstConflict = -1;
            long long lastConflict = -1;

            int overlapStartMinute = 0;
            int overlapEndMinute = 0;

            for (long long day = firstDay;
                 day <= lastDay; day++)
            {
                Date current = daysToDate(day);

                if (!occursOn(events[i], current) ||
                    !occursOn(events[j], current))
                    continue;

                int start1 = events[i].hour * 60 +
                             events[i].minute;

                int end1 = start1 + events[i].duration;

                int start2 = events[j].hour * 60 +
                             events[j].minute;

                int end2 = start2 + events[j].duration;

                int overlapStart =
                    start1 > start2 ? start1 : start2;

                int overlapEnd =
                    end1 < end2 ? end1 : end2;

                if (overlapStart < overlapEnd)
                {
                    if (count == 0)
                    {
                        firstConflict = day;
                        overlapStartMinute = overlapStart;
                        overlapEndMinute = overlapEnd;
                    }

                    lastConflict = day;
                    count++;
                }
            }

            // Print only once for each conflicting pair

            if (count > 0)
            {
                Date first = daysToDate(firstConflict);
                Date last = daysToDate(lastConflict);

                printf("\nConflict detected!\n");

                printf("Event 1: %s\n", events[i].name);
                printf("Event 2: %s\n", events[j].name);

                printf("First occurrence: %04d-%02d-%02d\n",
                       first.year, first.month, first.day);

                printf("Last occurrence: %04d-%02d-%02d\n",
                       last.year, last.month, last.day);

                printf("Overlap: %02d:%02d to %02d:%02d\n",
                       overlapStartMinute / 60,
                       overlapStartMinute % 60,
                       overlapEndMinute / 60,
                       overlapEndMinute % 60);

                printf("Number of overlapping dates: %d\n",
                       count);

                totalConflicts++;
            }
        }
    }

    printf("\n====================================\n");
    printf("Total conflicting event pairs: %d\n",
           totalConflicts);
    printf("====================================\n");

    if (totalConflicts == 0)
        printf("No scheduling conflicts found!\n");
}
/* Main menu */

int main()
{
    int choice;

    loadEvents();

    do
    {
        printf("\n====================================\n");
        printf(" CALENDAR & RECURRING EVENT ENGINE\n");
        printf("====================================\n");

        printf("1. Display Calendar\n");
        printf("2. Add Recurring Event\n");
        printf("3. View Saved Events\n");
        printf("4. Detect Event Conflicts\n");
        printf("5. Exit\n");

        printf("\nEnter your choice: ");

        if (scanf("%d", &choice) != 1)
        {
            printf("Invalid input!\n");
            return 0;
        }
        switch (choice)
        {
            case 1:
                displayCalendar();
                break;

            case 2:
                addEvent();
                break;

            case 3:
                displayEvents();
                break;

            case 4:
                detectConflicts();
                break;

            case 5:
                printf("\nThank you for using the Calendar Engine!\n");
                break;

            default:
                printf("\nInvalid choice! Try again.\n");
        }

    } while (choice != 5);

    return 0;
}
