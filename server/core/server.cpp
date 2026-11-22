#include "server.hpp"

#include <chrono>
#include <csignal>
#include <thread>

#include "worker.hpp"

namespace server::core
{
namespace
{
    std::atomic<bool> g_KeepRunning {true};

    // call back function, on ctrl+c, kill, systemd stop, docker stop.
    void handle_stop_signal(int /*sig*/)
    {
        g_KeepRunning = false;
    }
}// anonymous namespace

AsyncTCPServer::AsyncTCPServer():
    m_work(std::make_unique<asio::io_service::work>(m_ios))
{}

void AsyncTCPServer::Run(unsigned short port_num, std::size_t thread_pool_size)
{
    if(thread_pool_size == 0 || thread_pool_size > 2 * std::thread::hardware_concurrency())
    {
        thread_pool_size = 2;
    }

    m_isServerRunning = std::make_shared<std::atomic<bool>>(true);
    m_clients         = std::make_shared<std::list<clientInterface>>();
    m_writeQueue      = std::make_shared<std::queue<Request>>();

    m_acc = std::make_unique<Acceptor>(m_ios, port_num, m_clients, m_writeQueue, m_isServerRunning);
    m_acc->Start();

    for(std::size_t i{0}; i < thread_pool_size; ++i)
    {
        auto process = std::make_unique<std::thread>([this](){m_ios.run();});

        m_threadpool.push_back(std::move(process));
    }

    // Thread in charge of writing to clients.
    auto writethread = std::make_unique<std::thread>( [this](){Worker worker(m_writeQueue, m_clients, m_isServerRunning); });
    m_threadpool.push_back(std::move(writethread));

    std::signal(SIGINT, handle_stop_signal);
    std::signal(SIGTERM, handle_stop_signal);

    // loop until: ctrl+c, kill, systemd stop, docker stop.
    while (g_KeepRunning && m_isServerRunning)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

    m_isServerRunning->store(false);
    this->Stop();
}

void AsyncTCPServer::Stop()
{
    m_acc->Stop();
    m_ios.stop();

    for(auto& ptrThread: m_threadpool)
    {
        ptrThread->join();
    }
}
}// namespace server::core
