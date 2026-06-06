#include "codexion.h"

long	get_ms()
{
	struct timeval	tv;
	long			now;

	gettimeofday(&tv, NULL);
	now = (long)tv.tv_sec * 1000L + (long)tv.tv_usec / 1000;
	return (now - g_start_time);
}


int try_acquire_both_dongles(coder_t *c)
{
	pthread_mutex_lock(&c->ldongle->mutex);
    if (!c->ldongle->avaible || get_ms() < c->ldongle->cooldown)
    {
        pthread_mutex_unlock(&c->ldongle->mutex);
        return (0); // Problem here maybe since it return before the second dongle
    }

    pthread_mutex_lock(&c->rdongle->mutex);

    if (!c->rdongle->avaible || get_ms() < c->rdongle->cooldown)
    {
        pthread_mutex_unlock(&c->rdongle->mutex);
        pthread_mutex_unlock(&c->ldongle->mutex);
        return (0);
    }

    c->ldongle->avaible = 0;
    c->rdongle->avaible = 0;

    pthread_mutex_unlock(&c->rdongle->mutex);
    pthread_mutex_unlock(&c->ldongle->mutex);

    return (1);
}

void    release_both_dongles(coder_t *c)
{
    pthread_mutex_lock(&c->ldongle->mutex);
    c->ldongle->cooldown = get_ms() + c->shared->dongle_cd;
    c->ldongle->avaible = 1;
    pthread_cond_broadcast(&c->ldongle->cond);
    pthread_mutex_unlock(&c->ldongle->mutex);

    pthread_mutex_lock(&c->rdongle->mutex);
    c->rdongle->cooldown = get_ms() + c->shared->dongle_cd;
    c->rdongle->avaible = 1;
    pthread_cond_broadcast(&c->rdongle->cond);
    pthread_mutex_unlock(&c->rdongle->mutex);
}

void    *fn_monitor(void *arg)
{
    monitor_t *monitor = (monitor_t*)arg;
    shared_t *s = monitor->shared;
    coder_t *coders = monitor->coders;
    int i;
    int is_done;
    long now;

	pthread_mutex_lock(&g_log_mutex);
    printf("MONITOR: Started with %d coders, burnout_time=%d\n", s->nb_coders, s->burnout_time);
	pthread_mutex_unlock(&g_log_mutex);

	while (s->sim_turns)
    {
        // Check for burnout
        i = 0;
        while (i < s->nb_coders && s->sim_turns)
        {
            if (coders[i].compiles_done < s->required_compiles) // problem here maybe
            {
                now = get_ms();
                long deadline = coders[i].last_compile + s->burnout_time;

                // Debug: print status every 50 checks
                static int debug_counter = 0;
                if (debug_counter++ % 50 == 0)
                {
					pthread_mutex_lock(&g_log_mutex);
                    printf("DEBUG: Coder %d: compiles=%d/%d, last_compile=%ld, now=%ld, deadline=%ld\n",
                           coders[i].id,
                           coders[i].compiles_done,
                           s->required_compiles,
                           coders[i].last_compile,
                           now,
                           deadline);
					pthread_mutex_unlock(&g_log_mutex);

                }

                if (now > deadline && coders[i].last_compile != 0)
                {
					pthread_mutex_lock(&g_log_mutex);
					printf("%ld %d burned out (now=%ld > deadline=%ld)\n", now, coders[i].id, now, deadline);
					pthread_mutex_unlock(&g_log_mutex);

                    s->sim_turns = 0;
                    return (NULL);
                }
            }
            i++;
        }

        // Check if all done
        i = 0;
        is_done = 1;
        while (i < s->nb_coders && is_done)
        {
            if (coders[i].compiles_done < s->required_compiles)
                is_done = 0;
            i++;
        }

        if (is_done)
        {
			pthread_mutex_lock(&g_log_mutex);
            printf("MONITOR: All coders completed!\n");
			pthread_mutex_unlock(&g_log_mutex);

			s->sim_turns = 0;
            return (NULL);
        }

        usleep(10000);
    }
    return (NULL);
}

void	*fn(void *arg)
{
	coder_t		*c;
	shared_t	*s;
	long		compile_start;

	c = (coder_t*)arg;
	s = c->shared;

    // deadlock problem solved with a usleep
    usleep((c->id * 100) * 1000);
	while (s->sim_turns && c->compiles_done < s->required_compiles)
	{
		if (c->state == 0)
		{
			compile_start = get_ms();

			if (s->scheduler == 1)
				c->deadline = compile_start + s->burnout_time;

			int got_both = 0;
			while (!got_both && s->sim_turns)
			{
				got_both = try_acquire_both_dongles(c);
				if (!got_both && s->sim_turns)
					usleep(10000);
			}
			// get_dongle(c->ldongle, c);
			if (!s->sim_turns)
				break;
			pthread_mutex_lock(&g_log_mutex);
			printf("%ld %d has taken a dongle\n", get_ms(), c->id);
			printf("%ld %d has taken a dongle\n", get_ms(), c->id);
			printf("%ld %d is compiling\n", get_ms(), c->id);
			pthread_mutex_unlock(&g_log_mutex);
			usleep(s->compile_time * 1000);

			c->compiles_done ++;
			c->last_compile = compile_start;

			release_both_dongles(c);

			c->state = 1;
		}
		else if (c->state == 1)
		{
			pthread_mutex_lock(&g_log_mutex);
			printf("%ld %d is debugging\n", get_ms(), c->id);
			pthread_mutex_unlock(&g_log_mutex);
			usleep(s->debug_time * 1000);
			c->state = 2;
		}
		else if (c->state == 2)
		{
			pthread_mutex_lock(&g_log_mutex);
			printf("%ld %d is refactoring\n", get_ms(), c->id);
			pthread_mutex_unlock(&g_log_mutex);
			usleep(s->refactor_time * 1000);
			c->state = 0;
		}
	}
	printf("%ld CODER %d: Completed! Total compiles: %d\n",
       get_ms(), c->id, c->compiles_done);
	return (NULL);
}