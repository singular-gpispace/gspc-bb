#include <interface/execute.hpp>
#include <interface/Workflow.hpp>
#include <installation.hpp>

#include <gspc/drts/client.hpp>
#include <gspc/drts/drts.hpp>
#include <gspc/drts/scoped_rifd.hpp>

#include <gspc/util/executable_path.hpp>

#include <chrono>
#include <string>

namespace buchberger_module
{
  namespace execution
  {
    ParametersDescription options()
    {
      namespace po = boost::program_options;

      ParametersDescription driver_opts ("Worker Topology");
      driver_opts.add_options()("topology", po::value<std::string>()->required());      
      driver_opts.add (gspc::options::drts());
      driver_opts.add (gspc::options::logging());
      driver_opts.add (gspc::options::scoped_rifd());

      return driver_opts;
    }
  }

  WorkflowResult execute (Parameters parameters, Workflow const& workflow)
  {
    singular_buchberger::installation installation_obj;
    gspc::installation const installation
     (installation_obj.gspc_installation (parameters));
    gspc::scoped_rifds rifds(gspc::rifd::strategy {parameters},
                             gspc::rifd::hostnames {parameters},
                             gspc::rifd::port {parameters},
                             installation);


    gspc::scoped_runtime_system drts (parameters,
                                      installation,
                                      parameters.at ("topology").as<std::string>(),
                                      rifds.entry_points());

    gspc::workflow const workflow_obj
      (installation_obj.workflow_all());

    gspc::client client {drts};
    auto const measure_timings = parameters.at ("measure-timings").as<int>();

    if (measure_timings == 0)
    {
      return client.put_and_run (workflow_obj, workflow.inputs().map());
    }

    auto const workflow_start = std::chrono::steady_clock::now();
    auto results = client.put_and_run (workflow_obj, workflow.inputs().map());
    auto const workflow_stop = std::chrono::steady_clock::now();
    auto const workflow_runtime = std::chrono::duration<double, std::milli>
      (workflow_stop - workflow_start).count();
    results.emplace ("workflow_runtime", workflow_runtime);

    return results;
  }
}
