// AUTO-DRAFT from postgres/postgres PR #db428715000fc4de77b93bb69ae4cf5e431c5865
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdbool.h>
#include <time.h>
  // <<< BUG ANCHOR
typedef struct PVSharedCostParams
{
	/*
	 * The generation counter is incremented by the leader process each time
	 * it updates the shared cost-based vacuum delay parameters. Parallel
	 * vacuum workers compare it with their local generation,
	 * shared_params_generation_local, to detect whether they need to refresh
	 * their local parameters. The generation starts from 1 so that a freshly
	 * started worker (whose local copy is 0) will always load the initial
	 * parameters on its first check.
	 */
	pg_atomic_uint32 generation;

	slock_t		mutex;			/* protects all fields below */

	/* Parameters to share with parallel workers */
	double		cost_delay;
	int			cost_limit;
	int			cost_page_dirty;
	int			cost_page_hit;
	int			cost_page_miss;
	bool		track_cost_delay_timing;
} PVSharedCostParams;
/* …（同文件无关代码省略）… */
typedef enum PVIndVacStatus
{
	PARALLEL_INDVAC_STATUS_INITIAL = 0,
	PARALLEL_INDVAC_STATUS_NEED_BULKDELETE,
	PARALLEL_INDVAC_STATUS_NEED_CLEANUP,
	PARALLEL_INDVAC_STATUS_COMPLETED,
} PVIndVacStatus;
/* …（同文件无关代码省略）… */
typedef struct PVIndStats
{
	/*
	 * The following two fields are set by leader process before executing
	 * parallel index vacuum or parallel index cleanup.  These fields are not
	 * fixed for the entire VACUUM operation.  They are only fixed for an
	 * individual parallel index vacuum and cleanup.
	 *
	 * parallel_workers_can_process is true if both leader and worker can
	 * process the index, otherwise only leader can process it.
	 */
	PVIndVacStatus status;
	bool		parallel_workers_can_process;

	/*
	 * Individual worker or leader stores the result of index vacuum or
	 * cleanup.
	 */
	bool		istat_updated;	/* are the stats updated? */
	IndexBulkDeleteResult istat;
} PVIndStats;
/* …（同文件无关代码省略）… */

	InitializeParallelDSM(pcxt);

	/* Prepare index vacuum stats */
	indstats = (PVIndStats *) shm_toc_allocate(pcxt->toc, est_indstats_len);
	MemSet(indstats, 0, est_indstats_len);
/* …（同文件无关代码省略）… */

	/*
	 * Initialize shared cost-based vacuum delay parameters if it's for
	 * autovacuum and the parallel context has workers. Note that the parallel
	 * context falls back to the leader's private memory with no workers and
	 * no segment when the maximum number of DSM segments has been reached.
	 * There are then no workers to propagate the parameters to, and no
	 * segment to register the detach callback on.
	 */
	if (shared->is_autovacuum && pcxt->nworkers > 0)
	{
		parallel_vacuum_set_cost_parameters(&shared->cost_params);
		pg_atomic_init_u32(&shared->cost_params.generation, 1);
/* …（同文件无关代码省略）… */
static inline void
parallel_vacuum_set_cost_parameters(PVSharedCostParams *params)
{
	params->cost_delay = vacuum_cost_delay;
	params->cost_limit = vacuum_cost_limit;
	params->cost_page_dirty = VacuumCostPageDirty;
	params->cost_page_hit = VacuumCostPageHit;
	params->cost_page_miss = VacuumCostPageMiss;
	params->track_cost_delay_timing = track_cost_delay_timing;
}
