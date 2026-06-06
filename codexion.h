#ifndef CODEXION_H
# define CODEXION_H

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/time.h>
#include <pthread.h>
#include "pq.h"


extern long g_start_time;
extern pthread_mutex_t g_log_mutex;

extern int nb_coders;
extern int nb_tot_compiles;
extern int schedule;
extern int dongle_cd;
extern int burnout_time;
extern int time_to_compile;
extern int time_to_debug;
extern int time_to_refactor;

typedef struct
{
	pthread_mutex_t	mutex;
	pthread_cond_t	cond;
	pthread_t		thread;
	int				sim_turns;

	// input vars
	int				nb_coders;
	int				burnout_time;
	int				compile_time;
	int				debug_time;
	int				refactor_time;
	int				required_compiles;
	int				dongle_cd;
	int				scheduler;
}	shared_t;

typedef struct
{
	pthread_mutex_t	mutex;
	pthread_cond_t	cond;
	int				avaible; // if they are free
	long			cooldown; // time when they are free to use
	pq_t			*pq; // priority queue

}	dongle_t;

typedef struct
{
	pthread_t	thread;
	int			id;
	int			state;
	int			compiles_done;
	long		last_compile;
	float		deadline;
	dongle_t	*ldongle;
	dongle_t	*rdongle;
	shared_t	*shared;
}	coder_t;

typedef struct
{
	shared_t	*shared;
	dongle_t	*dongles;
	coder_t		*coders;
}	monitor_t;

long	get_ms();
int		try_acquire_both_dongles(coder_t *c);
void	release_both_dongles(coder_t *c);
void	*fn_monitor(void *arg);
void	*fn(void *arg);

#endif