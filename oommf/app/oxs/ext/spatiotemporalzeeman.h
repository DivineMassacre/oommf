/* FILE: spatiotemporalzeeman.h         -*-Mode: c++-*-
 *
 * Spatiotemporal Zeeman (applied field) energy, derived from Oxs_StageZeeman class.
 * The field may be spatially varying and changes EVERY ITERATION (not just per stage).
 * This is achieved by overriding the UpdateCache method to check time instead of stage.
 *
 * MIF syntax:
 *   Specify Oxs_TimeStepZeeman:name {
 *     script Tcl_proc           # Required: f(total_time) → tlist
 *     dt value                  # Optional: time step (default: 0 = every iteration)
 *     multiplier value          # Optional: default 1.0
 *   }
 *
 * The Tcl procedure should return a list of 3*N values:
 *   {Hx_0 Hy_0 Hz_0 Hx_1 Hy_1 Hz_1 ... Hx_N Hy_N Hz_N}
 * where N is the number of cells in the mesh.
 *
 * Example:
 *   proc MyField { total_time } {
 *       set H_list {}
 *       foreach {x y z} $cell_positions {
 *           set Hx [expr {$H0 * sin($k*$x - $omega*$total_time)}]
 *           lappend H_list $Hx 0 0
 *       }
 *       return $H_list
 *   }
 *
 *   Specify Oxs_TimeStepZeeman:myZeeman {
 *       script MyField
 *   }
 */

#ifndef _OXS_SPATIOTEMPORALZEEMAN
#define _OXS_SPATIOTEMPORALZEEMAN

#include <string>
#include <vector>

#include "nb.h"

#include "stagezeeman.h"
#include "chunkenergy.h"
#include "energy.h"
#include "output.h"
#include "threevector.h"
#include "vectorfield.h"

OC_USE_STD_NAMESPACE;
OC_USE_STRING;

/* End includes */

class Oxs_TimeStepZeeman : public Oxs_ChunkEnergy {
private:
    OC_REAL8m hmult;                 // Field multiplier (like StageZeeman)
    OC_REAL8m dt;                    // Time step for updates (0 = every iteration)
    mutable OC_REAL8m last_time;     // Last update time
    mutable OC_BOOL time_valid;      // Cache validity flag
    
    // Cell positions cache (to avoid recomputing centers)
    mutable vector<ThreeVector> cell_positions_cache;
    mutable OC_UINT4m cached_mesh_id;
    
    // Field cache (like StageZeeman)
    mutable OC_UINT4m mesh_id;
    mutable Oxs_MeshValue<ThreeVector> stagefield;
    mutable OC_REAL8m energy_density_error_estimate;
    
    // Tcl command for field evaluation
    Nb_TclCommand time_cmd;
    vector<Nb_TclCommandLineOption> time_command_options;
    
    // Cache update routines
    void UpdateCellPositions(const Oxs_Mesh* mesh) const;
    void UpdateTimeCache(const Oxs_SimState& state) const;
    void UpdateCache(const Oxs_SimState& state) const;

protected:
    // Oxs_ChunkEnergy interface
    virtual void ComputeEnergyChunkInitialize
    (const Oxs_SimState& state,
     Oxs_ComputeEnergyDataThreaded& ocedt,
     Oc_AlignedVector<Oxs_ComputeEnergyDataThreadedAux>& thread_ocedtaux,
     int number_of_threads) const;
    
    virtual void ComputeEnergyChunk
    (const Oxs_SimState& state,
     Oxs_ComputeEnergyDataThreaded& ocedt,
     Oxs_ComputeEnergyDataThreadedAux& ocedtaux,
     OC_INDEX node_start,
     OC_INDEX node_stop,
     int threadnumber) const;

public:
    virtual const char* ClassName() const;
    
    Oxs_TimeStepZeeman
    (const char* name,      // Child instance id
     Oxs_Director* newdtr,  // App director
     const char* argstr);   // MIF input block parameters
    
    virtual ~Oxs_TimeStepZeeman();
    
    virtual OC_BOOL Init();
    
    // Oxs_Energy interface
    virtual void GetEnergy(const Oxs_SimState& state, Oxs_EnergyData& oed) const;
    
    // StageZeeman compatibility - no stage preferences
    virtual void StageRequestCount(unsigned int& min, unsigned int& max) const {
        min = 0;
        max = UINT_MAX;
    }
};

#endif // _OXS_SPATIOTEMPORALZEEMAN
