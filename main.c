
/*

ALLOWED METHODS:
pthread_create, pthread_join, pthread_mutex_init,
pthread_mutex_lock,
pthread_mutex_unlock, pthread_mutex_destroy,
pthread_cond_init,
pthread_cond_wait, pthread_cond_timedwait,
pthread_cond_broadcast,
pthread_cond_destroy, gettimeofday, usleep, write,
malloc, free,
printf, fprintf, strcmp, strlen, atoi, memset
*/

/*
ARGS:
number_of_coders time_to_burnout time_to_compile
time_to_debug
time_to_refactor number_of_compiles_required
dongle_cooldown scheduler
*/

#include "codexion.h"

// Input Placeholder
int nb_coders = 12;
int nb_tot_compiles = 12;
int schedule = 0;  // EDF
int dongle_cd = 50;
int burnout_time = 2000;
int time_to_compile = 200;
int time_to_debug = 100;
int time_to_refactor = 100;

 // global variable because i have problem with timing
long	g_start_time = 0;

// log mutex to prevent output deformation
pthread_mutex_t g_log_mutex = PTHREAD_MUTEX_INITIALIZER;

int	main(int argc, char **argv)
{

	dongle_t	dongles[nb_coders];
	coder_t		coders[nb_coders];
	shared_t	shared;
	monitor_t	monitor;

	int			counter;
	// tmp solution to input check
	g_start_time = get_ms();
	counter = 0;
	shared.sim_turns = 1;
	shared.burnout_time = burnout_time;
	shared.compile_time = time_to_compile;
	shared.debug_time = time_to_debug;
	shared.dongle_cd = dongle_cd;
	shared.nb_coders = nb_coders;
	shared.refactor_time = time_to_refactor;
	shared.required_compiles = nb_tot_compiles;
	shared.scheduler = schedule;


	while (counter < nb_coders)
	{
		// coders init
		coders[counter].last_compile = get_ms();
		coders[counter].state = 0;
		coders[counter].deadline = 0.0f;
		coders[counter].id = counter + 1;
		coders[counter].compiles_done = 0;
		coders[counter].shared = &shared;
		coders[counter].ldongle = &dongles[counter];
		coders[counter].rdongle = &dongles[(counter + 1) % nb_coders];

		// dongles init
		dongles[counter].pq = NULL;
		dongles[counter].avaible = 1;

		// pthread init
		pthread_mutex_init(&dongles[counter].mutex, NULL);
		pthread_cond_init(&dongles[counter].cond, NULL);
		pthread_create(&coders[counter].thread, NULL, fn, (void*)&coders[counter]);

		counter ++;
	}

	monitor.shared = &shared;
	monitor.coders = coders;
	monitor.dongles = dongles;
	pthread_mutex_init(&shared.mutex, NULL);
	pthread_cond_init(&shared.cond, NULL);
	pthread_create(&shared.thread, NULL, fn_monitor, (void*)&monitor);


	counter = 0;
	pthread_join(shared.thread, NULL);
	while (counter < nb_coders)
	{
		pthread_join(coders[counter].thread, NULL);

		pthread_mutex_destroy(&dongles[counter].mutex);
		pthread_cond_destroy(&dongles[counter].cond);
		pq_free(dongles[counter].pq);

		counter ++;
	}
	counter = 0;
	while (counter < nb_coders)
	{
		printf("%d HAS DONE %i COMPILES\n", coders[counter].id, coders[counter].compiles_done);
		counter ++;
	}
	pthread_mutex_destroy(&shared.mutex);
	pthread_cond_destroy(&shared.cond);

	printf("Thread Free\n");
}